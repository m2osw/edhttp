// Copyright (c) 2011-2026  Made to Order Software Corp.  All Rights Reserved
//
// https://snapwebsites.org/project/edhttp
// contact@m2osw.com
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

/** \file
 * \brief Cache handling for HTTP clients.
 *
 * The key used by browsers include the following parameters:
 *
 * * method (GET and HEAD)
 * * full target URI
 *   - origin (this is what we set the Origin header to)
 *     + scheme
 *     + host
 *     + port
 *   - path
 *   - query string (as is)
 * * any request headers specified by the response's Vary header
 *
 * On out end, though, we really only cache GET requests and use HEAD
 * requests to update the data of a GET if it exists. Anything else,
 * except OPTIONS, generates a call to the invalidate() function instead.
 * The OPTIONS does nothing (not cached and no invalidation).
 *
 * Further, the cache data is isolated by the top-level origin (cache
 * partitioning). i.e. data from domain A cannot be mixed with data
 * from domain B based on the origin (a.k.a. assuming www.example.com
 * and app.example.com are two different websites with different origins,
 * then the cache from one cannot be used by the other). Note that
 * partitioning is particularly important if you execute the JavaScript
 * of a page. If not, then having a single central cache is still very
 * safe.
 *
 * Note that the query string is used as is. That means "?a=1&b=2" is
 * not the same as "?b=2&a=1".
 *
 * Of course, the fragment is totally ignored by caches. It only defines
 * a position within the page and it doesn't get sent to the server anyway.
 *
 * If the server response says "Vary: *" then nothing can be cached.
 *
 * About the method, the PATCH, POST, PUT, and DELETE actually invalidate the
 * cache.
 */

// self
//
#include    <edhttp/http_cache.h>

#include    <edhttp/exception.h>
#include    <edhttp/http_cache_control.h>
#include    <edhttp/http_request.h>
#include    <edhttp/names.h>
#include    <edhttp/parametrized_value_list.h>
#include    <edhttp/token.h>


// snaplogger
//
//#include    <snaplogger/message.h>


// magpie
//
#include    <magpie/cache.h>


// libtld
//
#include    <libtld/tld.h>


// snaplogger
//
#include    <snaplogger/message.h>


// libaddr
//
//#include    <libaddr/addr_parser.h>


// snapdev
//
#include    <snapdev/compare_switch_string.h>
#include    <snapdev/to_lower.h>


// C++
//
#include    <algorithm>
//#include    <iostream>
//#include    <sstream>


// last include
//
#include    <snapdev/poison.h>



namespace edhttp
{
namespace cache
{
namespace
{



// one cache entry can have multiple variants
//
class page_variants
{
public:
    typedef std::shared_ptr<page_variants>      pointer_t;

    static constexpr std::size_t const          MAX_VARIANTS = 3;

    static std::string          uri_to_key(uri const & u);
    void                        add_response(http_response::pointer_t response);
    http_response::pointer_t    find_response(http_request::pointer_t request);

private:
    http_response::vector_t     f_responses = http_response::vector_t();
};


std::string page_variants::uri_to_key(uri const & u)
{
    std::string key;

    std::string const & scheme(u.scheme());
    int const port(u.get_port());

    // scheme
    //
    key += scheme;
    key += "://";

    // full domain name (should be origin?)
    //
    key += u.full_domain();

    // port if not default for HTTP or HTTPS
    //
    if((scheme != "http" || port != 80)
    && (scheme != "https" || port != 443))
    {
        key += ':';
        key += std::to_string(port);
    }

    // path if not empty
    //
    std::string const path(u.path());
    if(!path.empty())
    {
        key += '/';
        key += path;
    }

    // query string if not empty
    //
    std::string const query_string(u.query_string());
    if(!query_string.empty())
    {
        key += '?';
        key += query_string;
    }

    return key;
}


void page_variants::add_response(http_response::pointer_t response)
{
    std::string const vary_header(response->get_header(g_name_edhttp_field_vary));

    parametrized_value_list vary(vary_header, PARAMETRIZED_VALUE_MODE_VARY);
    parametrized_value::vector_t & vary_fields(vary.get_parts());
    if(vary_fields.empty())
    {
        f_responses.clear();
        f_responses.push_back(response);
        return;
    }

    http_request::pointer_t new_request(response->get_request());

    time_t oldest_date(0);
    std::size_t oldest_idx(0);
    for(std::size_t idx(0); idx < f_responses.size(); ++idx)
    {
        http_response::pointer_t r(f_responses[idx]);
        http_request::pointer_t old_request(r->get_request());
        bool found(true);
        for(auto const & p : vary_fields)
        {
            std::string const & name(p.get_name());
            if(snapdev::compare_exact_string<"*">(name))
            {
                // something that our client cache cannot compute varies
                // on the server side so we cannot cache this one
                //
                return;
            }
            if(new_request->get_header(name) != old_request->get_header(name))
            {
                found = false;
                break;
            }
        }
        if(found)
        {
            f_responses[idx] = response;
            return;
        }
        if(oldest_date == time_t())
        {
            oldest_date = f_responses[idx]->get_date();
            oldest_idx = idx;
        }
        else
        {
            time_t const date(f_responses[idx]->get_date());
            if(date < oldest_date)
            {
                oldest_date = date;
                oldest_idx = idx;
            }
        }
    }

    if(f_responses.size() >= MAX_VARIANTS)
    {
        f_responses.erase(f_responses.begin() + oldest_idx);
    }
    f_responses.push_back(response);
}


http_response::pointer_t page_variants::find_response(http_request::pointer_t request)
{
    if(f_responses.empty())
    {
        throw logic_error("logically the cache page_variants f_responses cannot ever be empty.");
    }

    // the request is new so it has no responses so we need to use one of
    // the responses found here
    //
    std::string const vary_header(f_responses[0]->get_header(g_name_edhttp_field_vary));

    parametrized_value_list vary(vary_header, PARAMETRIZED_VALUE_MODE_VARY);
    parametrized_value::vector_t & vary_fields(vary.get_parts());
    if(vary_fields.empty())
    {
        if(f_responses.size() != 1)
        {
            throw logic_error("logically the cache page_variants f_responses cannot ever be more than 1 if there is no Vary: ... header.");
        }

        return f_responses[0];
    }

    for(std::size_t idx(0); idx < f_responses.size(); ++idx)
    {
        http_response::pointer_t r(f_responses[idx]);
        http_request::pointer_t old_request(r->get_request());
        bool found(true);
        for(auto const & p : vary_fields)
        {
            std::string const & name(p.get_name());
            if(request->get_header(name) != old_request->get_header(name))
            {
                found = false;
                break;
            }
        }
        if(found)
        {
            return r;
        }
    }

    return http_response::pointer_t();
}



typedef magpie::cache<std::string, page_variants::pointer_t>    page_cache_t;

page_cache_t::pointer_t      g_page_cache = page_cache_t::pointer_t();


page_cache_t::pointer_t get_page_cache()
{
    if(g_page_cache == nullptr)
    {
        // TODO: look at given edhttp user the ability to set these parameters
        //
        magpie::options opts;
        opts.set_default_ttl(http_cache_control::AGE_MAXIMUM);
        opts.set_cleanup_interval(3'600);
        opts.set_count_limit(100'000);
        g_page_cache = std::make_shared<page_cache_t>(opts);
    }

    return g_page_cache;
}



} // no name namespace



void set(http_response::pointer_t response)
{
    http_request::pointer_t request(response->get_request());
    std::string const method(request->get_method());

    if(snapdev::compare_upper_exact_string<"GET">(method))
    //|| snapdev::compare_upper_exact_string<"HEAD">(method)) -- TODO: also add support for HEAD requests
    {
        std::string const cache_control_header(response->get_header(g_name_edhttp_field_cache_control));
        if(!cache_control_header.empty())
        {
            http_cache_control cache_control(cache_control_header, false);
            if(cache_control.get_no_store())
            {
                invalidate(request);
                return;
            }
        }

        // to make sure we do not depend on a `uri` class function which
        // could change under our feet, we gather the data we need and
        // build our key manually
        //
        // also since at the moment we limit our cache to just and only GET
        // and HEAD responses, we do not include the method in the key
        //
        page_variants::pointer_t variants;
        std::string const key(page_variants::uri_to_key(request->get_uri()));
        page_cache_t::pointer_t c(get_page_cache());
        page_cache_t::optional_t v(c->get(key));
        if(v.has_value())
        {
            variants = v.value();
        }
        else
        {
            variants = std::make_shared<page_variants>();
            c->set(key, variants);
        }
        variants->add_response(response);
        return;
    }

    if(snapdev::compare_upper_exact_string<"OPTIONS">(method))
    {
        // OPTIONS has no effects on caches and it is not expected to get
        // cached either
        //
        return;
    }

    invalidate(request);
}


http_response::pointer_t get(http_request::pointer_t request)
{
    std::string const key(page_variants::uri_to_key(request->get_uri()));
    page_cache_t::pointer_t c(get_page_cache());
    page_cache_t::optional_t v(c->get(key));
    if(!v.has_value())
    {
        return http_response::pointer_t();
    }

    return v.value()->find_response(request);
}


void invalidate(http_request::pointer_t request)
{
    std::string const key(page_variants::uri_to_key(request->get_uri()));
    page_cache_t::pointer_t c(get_page_cache());
    c->erase(key);
}



namespace cookie_jar
{
namespace
{



class domain_cookies
{
public:
    typedef std::shared_ptr<domain_cookies>     pointer_t;

    http_cookie::pointer_t  add(http_cookie::pointer_t cookie, http_request::pointer_t request, bool overwrite);
    http_cookie::vector_t   get(std::string const & name, std::string const & domain, std::string const & path);
    void                    del(std::string const & name, std::string const & domain, std::string const & path);

private:
    http_cookie::vector_t   f_cookies = http_cookie::vector_t();
};


http_cookie::pointer_t domain_cookies::add(http_cookie::pointer_t cookie, http_request::pointer_t request, bool overwrite)
{
    // cookies are keyed and need to be unique based on:
    //  * name
    //  * domain
    //  * path
    //
    std::string const & name(cookie->get_name());
    std::string domain(cookie->get_domain());
    std::string path(cookie->get_path());

    if(name.length() >= 7
    && snapdev::compare_upper_starts_with_string<"__HOST-">(name))
    {
        // the "__Host-..." introducer means we must have:
        //  * the exact path "/",
        //  * no domain, and
        //  * the Secure flag
        //
        if(path != "/")
        {
            SNAP_LOG_ERROR
                << "a cookie whose name starts with __Host-... must include the \"Path=/\" parameter."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
        if(!cookie->get_host_only())
        {
            SNAP_LOG_ERROR
                << "a cookie whose name starts with __Host-... must not itself define the \"Domain=...\" parameter (it has to be HostOnly)."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
        if(!cookie->get_secure())
        {
            SNAP_LOG_ERROR
                << "a cookie whose name starts with __Host-... must include the \"Secure\" parameter."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
    }
    else if(name.length() >= 9
         && snapdev::compare_upper_starts_with_string<"__SECURE-">(name))
    {
        // the "__Secure-..." introducer means we must have the Secure flag
        //
        if(!cookie->get_secure())
        {
            SNAP_LOG_ERROR
                << "a cookie whose name starts with __Secure-... must include the \"Secure\" parameter."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
    }

    // if the Path=... was not specified, pick that from the request
    //
    if(path.empty())
    {
        if(request == nullptr)
        {
            SNAP_LOG_ERROR
                << "the new cookie path is missing and the response has no request pointer."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
        path = request->get_path();
        std::string::size_type last_slash(path.rfind('/'));
        if(last_slash == 0)
        {
            ++last_slash;
        }
        path = path.substr(0, last_slash);
        cookie->set_path(path);
    }

    if(domain.empty())
    {
        if(request == nullptr)
        {
            throw logic_error("the add cannot be called without a request if the domain is empty."); // LCOV_EXCL_LINE
        }
        domain = request->get_host();
        cookie->set_domain(domain);
        cookie->set_host_only(); // prevent sub-domains from receiving that cookie
    }

    for(auto & c : f_cookies)
    {
        if(c->get_name() == name
        && c->get_domain() == domain
        && c->get_path() == path)
        {
            if(overwrite)
            {
                cookie->set_created_on(c->get_created_on());
                *c = *cookie;
                return c;
            }

            SNAP_LOG_WARNING
                << "cookie \""
                << name
                << "\" for domain \""
                << domain
                << "\" with path \""
                << path
                << "\" already exists."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
    }

    f_cookies.emplace_back(cookie);

    return cookie;
}


http_cookie::vector_t domain_cookies::get(std::string const & name, std::string const & domain, std::string const & path)
{
    http_cookie::vector_t result;

    auto it(f_cookies.begin());
    while(it != f_cookies.end())
    {
        if((*it)->get_type() == http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE)
        {
            it = f_cookies.erase(it);
        }
        else
        {
            if((*it)->key_match(name, domain, path))
            {
                result.push_back(*it);
            }
            ++it;
        }
    }

    std::sort(result.begin(), result.end(), [](http_cookie::pointer_t a, http_cookie::pointer_t b)
        {
            ssize_t s(a->get_path().length() - b->get_path().length());
            if(s != 0)
            {
                return s > 0;
            }

            return a->get_created_on() < b->get_created_on();
        });

    return result;
} // LCOV_EXCL_LINE


void domain_cookies::del(std::string const & name, std::string const & domain, std::string const & path)
{
    auto it(f_cookies.begin());
    while(it != f_cookies.end())
    {
        if((*it)->key_exact_match(name, domain, path))
        {
            it = f_cookies.erase(it);
        }
        else
        {
            ++it;
        }
    }
}



typedef magpie::cache<std::string, domain_cookies::pointer_t>    cookie_cache_t;

cookie_cache_t::pointer_t          g_cookie_cache = cookie_cache_t::pointer_t();


cookie_cache_t::pointer_t get_cookie_cache()
{
    if(g_cookie_cache == nullptr)
    {
        // TODO: look at given edhttp user the ability to set these parameters
        //
        magpie::options opts;
        opts.set_default_ttl(COOKIE_MAXIMUM_TIMEOUT);
        opts.set_cleanup_interval(3'600);
        opts.set_count_limit(5'000);
        g_cookie_cache = std::make_shared<cookie_cache_t>(opts);
    }

    return g_cookie_cache;
}


std::string key(std::string const & domain)
{
    tld_info info;
    char const * fd(domain.c_str());
    tld_result const r(::tld(fd, &info));
    if(r == TLD_RESULT_SUCCESS)
    {
        // search for the first '.' before the TLD
        //
        char const *d(fd + info.f_offset);
        if(d == fd)
        {
            return std::string();
        }
        for(; d > fd; --d)
        {
            if(d[-1] == '.')
            {
                break;
            }
        }
        return std::string(d, fd + domain.length());
    }

    // if we cannot find a valid TLD then this is either an IP address
    // or a special case such as "localhost" which are legal, but cannot
    // include sub-domains (viewed as HostOnly--this is set in the
    // cookie::set_domain() already)
    //
    return domain;
}



} // no name namespace



/** \brief Add a cookie to the cookie jar.
 *
 * This function adds a cookie to the HTTP response but first it verifies
 * that the cookie is considered valid.
 *
 * The input cookie gets duplicated in the HTTP response object. So
 * updating it later has no impact to the response itself.
 *
 * If the name of the cookie starts with "__Host-", then the cookie must
 * have a path defined, must be secure, and most not defined the domain
 * on entry.
 *
 * If the name of the cookie starts with "__Secure-", then the cookie
 * must be secure.
 *
 * Note that the "__Host-" and "__Secure-" casing is verified. If it does
 * not match, then the cookie is rejected and the function returns false.
 *
 * Before storing the cookie, the function checks whether it has a path.
 * If not, then it retrieves the request path and save that in the cookie.
 * Similarly, it verifies that the domain was defined, if not, similarly
 * it retrieves the domain from the request and saves that in the cookie.
 *
 * The unique key used is "name + domain + path". If all three match
 * between an existing cookie and the \p cookie parameter to be added,
 * then the function overwrites the existing cookie by default. If you
 * set the overwrite parameter to false, the function instead skips
 * setting that cookie, it sends a warning out and returns false.
 *
 * \note
 * The \p request parameter is only necessary if the cookie does not
 * include a domain name or path. Otherwise, it can be set to nullptr.
 *
 * \param[in,out] cookie  The cookie to be added.
 * \param[in] request  In case the Set-Cookie did not define a domain or
 *                     path used to retrieve that data from the request.
 * \param[in] overwrite  Whether to overwrite an existing cookie.
 *
 * \return true if the cookie was added, false otherwise.
 */
http_cookie::pointer_t add(http_cookie::pointer_t cookie, http_request::pointer_t request, bool overwrite)
{
    std::string domain(cookie->get_domain());
    bool const use_request_host(domain.empty());
    if(use_request_host)
    {
        if(request == nullptr)
        {
            SNAP_LOG_ERROR
                << "the new cookie domain is missing and no request pointer was specified."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
        domain = request->get_host();
    }
    domain = snapdev::to_lower(domain);

    if(!use_request_host
    && request != nullptr)
    {
        // if we are not using the request host, then we must make sure that
        // the domains are a match
        //
        std::string const host(request->get_host());
        if(host != domain
        && !host.ends_with("." + domain))
        {
            SNAP_LOG_ERROR
                << "cookie \""
                << cookie->get_name()
                << "\" with domain \""
                << domain
                << "\" does not match the request domain \""
                << host
                << "\"."
                << SNAP_LOG_SEND;
            return http_cookie::pointer_t();
        }
    }

    std::string const k(key(domain));
    if(k.empty())
    {
        return http_cookie::pointer_t();
    }
    cookie_cache_t::pointer_t c(get_cookie_cache());
    std::optional<domain_cookies::pointer_t> v(c->get(k));

    http_cookie_type_t const t(cookie->get_type());
    if(t == http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE)
    {
        if(v.has_value())
        {
            std::string path(cookie->get_path());
            if(path.empty())
            {
                if(request == nullptr)
                {
                    SNAP_LOG_ERROR
                        << "the new cookie path is missing and the response has no request pointer; we cannot delete this cookie."
                        << SNAP_LOG_SEND;
                    return http_cookie::pointer_t();
                }
                path = request->get_path();
                std::string::size_type last_slash(path.rfind('/'));
                if(last_slash == 0)
                {
                    ++last_slash;
                }
                path = path.substr(0, last_slash);
            }
            v.value()->del(cookie->get_name(), domain, path);
        }
        return http_cookie::pointer_t();
    }

    if(v.has_value())
    {
        return v.value()->add(cookie, request, overwrite);
    }
    else
    {
        domain_cookies::pointer_t dc(std::make_shared<domain_cookies>());
        if(dc->add(cookie, request, overwrite))
        {
            magpie::set_result_t r(c->set(k, dc));
            if(r == magpie::set_result_t::SET_RESULT_ADDED
            || r == magpie::set_result_t::SET_RESULT_UPDATED)
            {
                return cookie;
            }
        }
    }

    return http_cookie::pointer_t();
}


http_cookie::vector_t get(std::string const & name, std::string domain, std::string const & path)
{
    if(domain.empty())
    {
        SNAP_LOG_ERROR
            << "to get a cookie, you must specify a domain name."
            << SNAP_LOG_SEND;
        return http_cookie::vector_t();
    }
    domain = snapdev::to_lower(domain);

    std::string k(key(domain));
    if(k.empty())
    {
        return http_cookie::vector_t();
    }
    cookie_cache_t::pointer_t c(get_cookie_cache());
    std::optional<domain_cookies::pointer_t> v(c->get(k));
    if(v.has_value())
    {
        return v.value()->get(name, domain, path);
    }

    return http_cookie::vector_t();
}



} // namespace cookie_jar
} // namespace cache
} // namespace edhttp
// vim: ts=4 sw=4 et
