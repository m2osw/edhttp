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


// self
//
#include    "edhttp/http_cookie.h"

#include    "edhttp/exception.h"
#include    "edhttp/http_date.h"
#include    "edhttp/names.h"
#include    "edhttp/parametrized_value_list.h"
#include    "edhttp/token.h"
#include    "edhttp/uri.h"
#include    "edhttp/utils.h"


// libutf8
//
#include    <libutf8/libutf8.h>


// advgetopt
//
#include    <advgetopt/validator_integer.h>


// libtld
//
#include    <libtld/tld.h>


// snapdev
//
#include    <snapdev/compare_switch_string.h>
#include    <snapdev/hexadecimal_string.h>
#include    <snapdev/not_used.h>
#include    <snapdev/to_lower.h>


// idn2
//
#include    <idn2.h>


// C
//
#include    <sys/time.h>


// last include
//
#include    <snapdev/poison.h>



namespace edhttp
{



/** \brief Create an invalid cookie (without a name).
 *
 * This function creates an invalid cookie. It is useful to create a
 * cookie from an HTTP `Set-Cookie: ...` header.
 */
http_cookie::http_cookie()
{
}


/** \brief Initializes the cookie.
 *
 * This function initializes the cookie. The default for any cookie
 * is to have the following parameters:
 *
 * \li The name as supplied here.
 * \li The cookie contents, empty by default.
 * \li The domain set to this website full domain unless the user defined a
 *     cookie domain as a site parameter (SNAP_NAME_CORE_COOKIE_DOMAIN).
 * \li A path set to "/".
 * \li No expiration date (i.e. cookie is for this session only, deleted when browser is closed)
 * \li Not partitioned
 * \li Not secure
 * \li Not limited to HTTP
 *
 * Note that the name of the cookie is set when you create it. I cannot be
 * changed later.
 *
 * \note
 * The name of a cookie is case sensitive. In other words cookie "foo" and
 * cookie "Foo" can coexist (although it certainly should not be used!)
 *
 * \warning
 * The cookie domain cannot be determined without a pointer to the snap
 * child object. If you do not have access to that pointer, make sure that
 * an object that has access calls the set_domain() at some point or the
 * cookie is likely to fail.
 *
 * \todo
 * If there is a redirect (i.e. we show website A but the user was
 * accessible website B,) then the default domain name will be wrong.
 * We should have a way to retrieve the primary domain name for this
 * purpose.
 *
 * \param[in] name  The name of the cookie.
 * \param[in] value  The value of the cookie. It can be binary data.
 *
 * \sa set_value()
 * \sa set_domain()
 * \sa set_path()
 * \sa set_delete()
 * \sa set_session()
 * \sa set_expires()
 * \sa set_expires_in()
 * \sa set_partitioned()
 * \sa set_secure()
 * \sa set_http_only()
 * \sa set_comment()
 * \sa set_comment_url()
 */
http_cookie::http_cookie(std::string const & name, std::string const & value)
    : f_name(name)
    , f_path("/")
{
    if(!is_token(f_name))
    {
        throw cookie_parse_exception("cookie name cannot be empty or include a reserved character.");
    }

    // TODO: here f_snap would always be nullptr but in snap we could
    //       determine a cookie domain in this way
    //
    //if(f_snap)
    //{
    //    libdbproxy::value cookie_domain(f_snap->get_site_parameter(snap::get_name(name_t::SNAP_NAME_CORE_COOKIE_DOMAIN)));
    //    if(cookie_domain.nullValue())
    //    {
    //        // use the fully qualified website domain name
    //        f_domain = f_snap->get_website_key();
    //    }
    //    else
    //    {
    //        f_domain = cookie_domain.stringValue();
    //    }
    //}

    set_value(value);
}


/** \brief Reset the cookie to its default value.
 *
 * This function resets the cookie to its default value except for the name,
 * the value, and the path which gets reset to "/" if the name is not empty.
 * All the other values are reset to their default.
 */
void http_cookie::reset()
{
    std::string name;
    std::string value;

    std::swap(name, f_name);
    std::swap(value, f_value);

    *this = http_cookie();

    std::swap(name, f_name);
    std::swap(value, f_value);
    if(!f_name.empty())
    {
        f_path = "/";
    }
}


/** \brief Set the value of the cookie.
 *
 * This function allows you to change the value of the cookie.
 * By default it is set to an empty string unless you define
 * the value in the constructor.
 *
 * The value cannot include controls, spaces, quotes, commas, semicolons,
 * backslash characters, or UTF-8 characters.
 *
 * \note
 * A value we receive from another system may inlcude such invalid characters.
 *
 * \param[in] value  The new value of the cookie.
 */
void http_cookie::set_value(std::string const & value)
{
    if(!is_valid_value(value))
    {
        throw cookie_parse_exception("cookie values are limited to visible ASCII characters except '\",;\\'.");
    }

    f_value = value;
}


/** \brief Set the cookie domain.
 *
 * This function is used to set the cookie domain although
 * it generally should not be required because the constructor
 * already does so automatically for you using the website
 * key as defined in the snap child.
 *
 * If you want to support many sub-domains, then you should
 * define the cookie domain as a site parameter instead.
 *
 * This version expects the \p domain name to be an ASCII version
 * (or punycode encoded). If you are dealing with user input
 * (opposed to a `Set-Cookie: ...; domain=<this>`), then look
 * at using the set_utf8_domain() instead. That other function
 * converts the parameter to a punycode (all ASCII) version first
 * then calls this function with the result.
 *
 * \note
 * Using the wrong domain name does nothing as the browser
 * ignores cookies with wrong domain names.
 *
 * \param[in] domain  The new domain name for this cookie.
 *
 * \sa get_domain();
 */
void http_cookie::set_domain(std::string domain)
{
    if(domain.empty())
    {
        f_domain.clear();
        set_host_only();
        return;
    }

    if(domain[0] == '.')
    {
        domain.erase(0, 1);
    }
    domain = snapdev::to_lower(domain);

    {
        tld_result const r(tld_validate_domain(domain));
        if(TLD_RESULT_SUCCESS != r)
        {
            throw cookie_parse_exception("invalid cookie domain.");
        }
    }

#if 0
    if(domain.empty())
    {
        throw cookie_parse_exception("the domain of a cookie cannot just be \".\".");
    }
    if(domain[0] == '.')
    {
        throw cookie_parse_exception("the domain of a cookie cannot start with more than one \".\".");
    }
    if(domain.length() > 253)
    {
        throw cookie_parse_exception("a domain name cannot be more than 253 characters total.");
    }

    // domains are used in the cookie jar and need to be all lowercase
    // we can also verify a few things as we're at it
    //
    int previous_character('\0');
    std::size_t label_start(0);
    for(std::size_t i(0); i < domain.length(); ++i)
    {
        int c(static_cast<unsigned char>(domain[i]));
        if(c >= 'A' && c <= 'Z')
        {
            domain[i] |= 0x20;
        }
        else
        {
            if((c < 'a' || c > 'z')
            && (c < '0' || c > '9')
            && c != '.' && c != '-' && c != '_')
            {
                throw cookie_parse_exception("the domain of a cookie must only include domain name compatible characters.");
            }
        }

        if(c == '.')
        {
            if(previous_character == '-')
            {
                throw cookie_parse_exception("a domain name segment cannot end with a \"-\".");
            }
            if(i - label_start > 63)
            {
                throw cookie_parse_exception("a domain name segment cannot be more than 63 characters long.");
            }
            label_start = i + 1;
        }
        else if(c == '-')
        {
            if(i == label_start)
            {
                throw cookie_parse_exception("a domain name segment cannot start with a \"-\".");
            }
            if(i - label_start == 3
            && previous_character == '-'
            && (domain[label_start] != 'x' || domain[label_start + 1] != 'n'))
            {
                throw cookie_parse_exception("a domain name segment cannot have two \"--\" in a row at position 3 and 4 which doesn't start with \"xn--\".");
            }
        }
        previous_character = c;
    }
    // note: verifying the last segment length is not required since we are
    //       about to call the tld() function which has no TLD that long
#endif

    // test special domains first (such as localhost)
    //
    bool const system_domain(is_accepted_domain(domain));
    set_host_only(system_domain);
    if(!system_domain)
    {
        // TODO: this won't work with international TLDs because we call
        //       tld() with punycode domain here; so we need to somehow
        //       fix that in tld() and have a choice there, I think. That
        //       is, have two sets of TLDs, one which is punycode and one
        //       which is UTF-8
        //
        tld_info info;
        char const * fd(domain.c_str());
        tld_result const r(::tld(fd, &info));
        if(r != TLD_RESULT_SUCCESS)
        {
            // TODO: add support for IP addresses

            // the URI is invalid or it doesn't end with a known TLD
            //
            throw cookie_parse_exception(
                      "invalid domain name (unknown TLD--error code: "
                    + std::to_string(static_cast<int>(r))
                    + ").");
        }
    }

    f_domain = domain;
}


void http_cookie::set_utf8_domain(std::string const & utf8_domain)
{
    char * raw_ascii(nullptr);
    int const r(idn2_to_ascii_8z(utf8_domain.c_str(), &raw_ascii, IDN2_NONTRANSITIONAL | IDN2_NFC_INPUT));
    std::unique_ptr<char, decltype(&idn2_free)> ascii_guard(raw_ascii, &idn2_free);
    if(r != IDN2_OK || raw_ascii == nullptr)
    {
        throw cookie_parse_exception("domain name includes invalid characters or too long a segment.");
    }
    set_domain(raw_ascii);
}


/** \brief Set an IP address as the domain.
 *
 * In a cookie, the `Domain=...` parameter must be a valid DNS domain name
 * and not an IP address. However, if the `Domain=...` is not specified and
 * the request was to a website using an IP address, then the cookie system
 * can still make use of that IP by calling this function. It saves the
 * IP in the f_domain field, so the get_domain() returns it (as a string).
 *
 * As a side effect, this function also forces the `HostOnly` to flag to
 * true. This means the cookie domain must match further requests one to
 * one (sub-domains are not possible on IP addresses anyway).
 *
 * \param[in] ip  The IP address to save as the domain of the cookie.
 */
void http_cookie::set_ip(addr::addr const & ip)
{
    set_host_only();
    f_domain = ip.to_ipv4or6_string(addr::STRING_IP_BRACKET_ADDRESS);
}


/** \brief Set the path where the cookie is to be saved.
 *
 * By default the cookie is setup to be viewed everywhere (i.e. the path
 * is set to "/".) To constrain the cookie to a section of a website
 * set the path to that section.
 *
 * This can be useful to setup a secure cookie so administrators can
 * get a special cookie that really only works in the administrative
 * part of the website (i.e. "/admin").
 *
 * The value must be ASCII only. If your paths may include UTF-8 characters,
 * then you must URL escape them using %XX notation. Use the
 * encode_and_set_path() function if you want to let the http_cookie
 * object do the work for you.
 *
 * The cookie path is kept encoded because the matching key of cookies
 * in the cookie jar requires the path to remain encoded.
 *
 * \note
 * It is possible to set the path to the empty string. When a server
 * creates a cookie, its path is set to "/" by default. This is different
 * from using "" in that, without a path specified, the Set-Cookie does
 * not include that parameter and the client is expected to use the
 * default path which is the same as the path in the request URI.
 *
 * \param[in] path  The new cookie path.
 *
 * \sa get_path()
 * \sa encode_and_set_path()
 */
void http_cookie::set_path(std::string const & path)
{
    if(!path.empty() && path[0] != '/')
    {
        throw cookie_parse_exception("the path of a cookie must start with a '/' character.");
    }

    if(!libutf8::is_valid_ascii(path, false)
    || path.find(';') != std::string::npos)
    {
        throw cookie_parse_exception("the path of a cookie must only include ASCII characters except controls and ';'.");
    }

    f_path = path;
}


/** \brief Encode and then set the path.
 *
 * The path of a cookie must be valid ASCII, no control characters and
 * no ';'. Also, many other characters get encoded by default, for all
 * sorts of safety reasons (such as the double quote (") character).
 *
 * This function takes care of that for you.
 *
 * Further, it replaces any '\\' character with '/'.
 *
 * Once \p raw_path was encoded, the function calls set_path() directly.
 *
 * \exception invalid_parameter
 * Even encoded paths cannot include control characters. This exception
 * is raised if a control character is found in the string.
 *
 * \param[in] raw_path  The path without encoding.
 *
 * \sa set_path()
 */
void http_cookie::encode_and_set_path(std::string raw_path)
{
    // first make sure the input does not include controls
    // and replace any '\' with a '/'
    //
    signed char has_utf8(0);
    for(auto & c : raw_path)
    {
        if(static_cast<unsigned char>(c) < 0x20 || c == 0x7F)
        {
            throw invalid_path("a cookie path cannot contain C0 control characters.");
        }
        has_utf8 |= c;
        if(c == '\\')
        {
            c = '/';
        }
    }
    if(has_utf8 < 0)
    {
        if(!libutf8::is_valid_utf8(raw_path, false))
        {
            throw invalid_path("this cookie path includes invalid UTF-8 character sequences.");
        }
    }

    set_path(urlencode(raw_path, g_name_edhttp_accepted_characters_cookie));
} // LCOV_EXCL_LINE


/** \brief Mark the cookie for deletion.
 *
 * This function sets the expiration date in the past so the cookie
 * gets deleted. It is usual to set the date to January 1, 1970
 * (i.e. Unix time of 0) and we do so here.
 *
 * \sa set_expire();
 * \sa set_session();
 * \sa get_type();
 */
void http_cookie::set_delete()
{
    // January 1, 1970 00:00:00 is represented as 0 (== COOKIE_DELETE)
    //
    f_expires = COOKIE_DELETE;
}


/** \brief Mark the cookie as a session cookie.
 *
 * This function invalidates the expiration date of the cookie, which is the
 * default. When the expiration date is invalid, it is not sent to the browser
 * and it transforms the cookie in a session cookie.
 *
 * This type of cookie only lasts until you close the browser window. For
 * sensitive accounts (dealing with e-Commerce and similar) it is a good idea
 * to use this form of cookie.
 *
 * \sa set_delete();
 * \sa set_expires();
 * \sa get_type();
 */
void http_cookie::set_session()
{
    // invalid expiration date; will not be included which makes the cookie
    // a session cookie (deleted when the window is closed)
    //
    f_expires = COOKIE_SESSION;
}


/** \brief Set the expiration date of the cookie.
 *
 * This function changes the expiration date to the specified date and time.
 *
 * In most cases, it is easier to use the set_expires_in() function which uses
 * now + the specified number of seconds. The result will be the same either
 * way because we only send an explicit expiration date and not a Max-Age
 * parameter.
 *
 * In order to create a session cookie (the default), you may set the date
 * to an invalid date or call the set_session() function:
 *
 * \code
 *   QDateTime invalid;
 *   cookie.set_expiration(invalid);
 * \endcode
 *
 * To delete a cookie, you can set the expiration date to a date in the past.
 * This is also achieved by calling the set_delete() function.
 *
 * \note
 * If the date represents a date more than 1 year in the future, then it
 * gets clamped.
 *
 * \param[in] date_time  The new expiration date and time.
 *
 * \sa set_session();
 * \sa set_delete();
 * \sa set_expires_in()
 * \sa get_expires();
 * \sa get_type();
 */
void http_cookie::set_expires(std::string const & date_time)
{
    time_t const dt(string_to_date(date_time));
    if(dt == -1 && errno != 0)
    {
        // TODO: show the errno and the input so we know why it failed
        //
        throw cookie_parse_exception("cookie expiration time invalid.");
    }

    set_expires(dt);
}


/** \brief Set the expiration date of the cookie.
 *
 * This function defines the expiration date of the cookie as \p date_time.
 *
 * If the date is before Jan 1st, 1601, then it is just ignored. The
 * function returns immediately.
 *
 * If the date is before now, then the cookie is marked as a deleted
 * cookie (expiration is set to 0 like the set_delete() function does).
 *
 * If the date is more than 400 days in the future then it gets clamped
 * to that limit.
 *
 * To set a cookie as a SESSION cookie, you cannot use this function.
 * Passing -1 will make the cookie a DELETE cookie instead. Make sure
 * to call the set_session() instead.
 *
 * \param[in] date_time  The new expiration date.
 */
void http_cookie::set_expires(time_t date_time)
{
    // any date before Jan 1, 1601 at midnight is ignored
    //
    if(date_time < -11644473600)
    {
        return;
    }

    time_t const now(time(nullptr));
    if(date_time < now)
    {
        // too late -- delete that cookie
        //
        f_expires = COOKIE_DELETE;
    }
    else
    {
        if(date_time - now > COOKIE_MAXIMUM_TIMEOUT)
        {
            // save 'now + 400 days' instead of date_time which is further
            // in the future
            //
            f_expires = now + COOKIE_MAXIMUM_TIMEOUT;
        }
        else
        {
            f_expires = date_time;
        }
    }
}


/** \brief This function sets the expiration date \p seconds in the future.
 *
 * This function is most often the one used and allows you to set the
 * expiration date of the cookie the specified number of \p seconds in
 * the future.
 *
 * The function makes use of the time() as the current date plus that number
 * of \p seconds. The cookie is sent with both, the `Expires` and `Max-Age`
 * fields. However, `Max-Age` is output only if positive. To delete a
 * cookie, we still make use of the Jan 1, 1970 date in `Expires`.
 *
 * \note
 * If \p seconds is a negative number, then the cookie is marked for
 * deletion. This is not in the RFC, but is somewhat conventional.
 *
 * \param[in] seconds  The number of seconds from now when the cookie expires.
 * If 0 or negative, then the cookie is marked as deleted instead.
 *
 * \sa set_expire()
 * \sa get_expires()
 * \sa set_delete()
 * \sa set_session()
 * \sa get_type()
 * \sa to_set_cookie_header()
 */
void http_cookie::set_expires_in(std::int64_t seconds)
{
    // clamp to 400 days
    //
    if(seconds > COOKIE_MAXIMUM_TIMEOUT)
    {
        seconds = COOKIE_MAXIMUM_TIMEOUT;
    }

    if(seconds <= 0)
    {
        f_expires = COOKIE_DELETE;
    }
    else
    {
        time_t const now(time(nullptr));
        f_expires = now + seconds;
    }
}


/** \brief Set the same site parameter of the cookie.
 *
 * A cookie can be required to only be sent to the exact same site. It can
 * also be made very lax so it gets sent to any domain.
 *
 * \param[in] same_site  The new same site setup.
 */
void http_cookie::set_same_site(http_same_site_t same_site)
{
    f_same_site = same_site;
}


/** \brief Mark the cookie as partitioned.
 *
 * By default cookies are not marked as partitioned. Call this function
 * with the \p partitioned parameter set to true so third party cookies
 * get partitioned properly.
 *
 * Note that a partitioned cookie implies a secure cookie, which means
 * you also need to call set_secure() with true if you want a valid
 * partitioned cookie.
 *
 * \param[in] partitioned  Whether the cookie should be made partitioned or not.
 *
 * \sa get_partitioned();
 */
void http_cookie::set_partitioned(bool partitioned)
{
    f_partitioned = partitioned;
}


/** \brief Mark the cookie as secure.
 *
 * By default cookies are not marked as secure. Call this function with
 * the \p secure parameter set to true so the cookie only travels between
 * the browser and the server if SSL is used.
 *
 * Note that a secure cookie is not seen if the user decides to access
 * your website using the HTTP protocol (opposed to the HTTPS protocol.)
 * Websites make use of a secure cookie when they have a certificate.
 *
 * \note
 * Snap! implements ways to support logged in users on non-secure
 * connections, but with much lower rights.
 *
 * \param[in] secure  Whether the cookie should be made secure or not.
 *
 * \sa get_secure();
 */
void http_cookie::set_secure(bool secure)
{
    f_secure = secure;
}


/** \brief Set the HttpOnly flag.
 *
 * This function changes the value of the HttpOnly flag. This flag is
 * used by browsers to prevent cookies from being visible form JavaScript.
 * This is important to avoid all sorts of session highjack attacks.
 *
 * By default the cookies are visible by JavaScript and other client
 * supported languages.
 *
 * \param[in] http_only  Whether this cookie is only for HTTP.
 *
 * \sa get_http_only();
 */
void http_cookie::set_http_only(bool http_only)
{
    f_http_only = http_only;
}


/** \brief Set the Host-Only attribute to \p host_only.
 *
 * This function sets the Host-Only attribute to true or false. By default
 * this is false because in most cases the server sends a Domain=...
 * attribute in their cookies. When the Domain=... is not defined, this
 * flag is set to true. That means the cookie can only be sent to that
 * specific host.
 *
 * http_response::add_cookie() sets this parameter to true if the cookie
 * being added did not define a domain name.
 *
 * \param[in] host_only  Mark the cookie as specific to that host (true) or
 * that host and any sub-domain of that host (false).
 */
void http_cookie::set_host_only(bool host_only)
{
    f_host_only = host_only;
}


void http_cookie::set_created_on(time_t t)
{
    f_created_on = t;
}


void http_cookie::update_last_accessed_on()
{
    f_last_accessed_on = time(nullptr);
}


std::string const & http_cookie::get_error_messages() const
{
    return f_error_messages;
}


/** \brief Verify that a cookie is considered valid.
 *
 * This function verifies that this cookie is considered valid.
 * If not valid or incomplete, it sets an error in the error
 * string that you can retrieve with get_error_messages().
 *
 * \param[in] verify_completeness  Verify whether the domain and path are
 * also defined (if not defaults will be assigned so it is not considered
 * and error in the from_set_cookie_header() function).
 *
 * \return a cookie_validity_t enumeration value representing the
 * current state.
 *
 * \sa get_error_messages()
 */
cookie_validity_t http_cookie::validate(bool verify_completeness) const
{
    if(!verify_completeness)
    {
        f_error_messages.clear();
    }

    if(f_name.empty())
    {
        f_error_messages = "cookie name cannot be empty.\n";
        return cookie_validity_t::COOKIE_VALIDITY_INVALID;
    }

    if(f_partitioned && !f_secure)
    {
        f_error_messages = "'Partitioned' cookies must also have the 'Secure' flag set.\n";
        return cookie_validity_t::COOKIE_VALIDITY_INVALID;
    }

    if(f_same_site == http_same_site_t::HTTP_SAME_SITE_NONE && !f_secure)
    {
        f_error_messages = "'SameSite=None' cookies must also have the 'Secure' flag set.\n";
        return cookie_validity_t::COOKIE_VALIDITY_INVALID;
    }

    if(!f_host_only && f_domain.empty())
    {
        f_error_messages = "non-'Host-Only' cookies must specify a domain.\n";
        return cookie_validity_t::COOKIE_VALIDITY_INVALID;
    }

    if(f_name.length() >= 9
    && snapdev::compare_upper_starts_with_string<"__SECURE-">(f_name))
    {
        if(!f_secure)
        {
            f_error_messages = "cookies with the '__Secure-' prefix in their name must have the 'Secure' flag set.\n";
            return cookie_validity_t::COOKIE_VALIDITY_INVALID;
        }
    }
    else if(f_name.length() >= 7
         && snapdev::compare_upper_starts_with_string<"__HOST-">(f_name))
    {
        if(!f_secure || !f_host_only || f_path != "/")
        {
            f_error_messages = "cookies with the '__Host-' prefix in their name require 'Secure', 'Path=/', and no 'Domain' attribute (\"HostOnly\").\n";
            return cookie_validity_t::COOKIE_VALIDITY_INVALID;
        }
    }

    // valid structure, check if runtime request context is still needed
    //
    if(verify_completeness)
    {
        if(f_domain.empty() || f_path.empty())
        {
            f_error_messages = "cookies domain or path is empty.\n";
            return cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE;
        }
    }

    return cookie_validity_t::COOKIE_VALIDITY_VALID;
}


/** \brief Retrieve the name of the cookie.
 *
 * The name of the cookie is set when you create it. It cannot be
 * changed.
 *
 * \return The name of the cookie.
 */
std::string const & http_cookie::get_name() const
{
    return f_name;
}


/** \brief Retrieve the cookie value.
 *
 * This function returns the cookie value as a QByteValue. If you set the cookie
 * as a string, then you can convert it back to a string with the following:
 *
 * \code
 * std::string const & v(cookie.get_value());
 * QString str(QString::fromUtf8(v.data(), v.size()));
 * \endcode
 *
 * \return A constant reference to the cookie contents.
 *
 * \sa set_value()
 */
std::string const & http_cookie::get_value() const
{
    return f_value;
}


/** \brief Get the current cookie type.
 *
 * Depending on how the expiration date is setup, the cookie may have
 * one of the following types:
 *
 * \li HTTP_COOKIE_TYPE_PERMANENT -- the expiration date and time is valid and in the future
 * \li HTTP_COOKIE_TYPE_SESSION -- the expiration date and time is not valid
 * \li HTTP_COOKIE_TYPE_DELETE -- the expiration date and time is in the past
 *
 * \return One of the HTTP_COOKIE_TYPE_... values.
 *
 * \sa set_expire()
 * \sa set_delete()
 * \sa set_session()
 * \sa get_expires()
 * \sa set_expires_in()
 */
http_cookie_type_t http_cookie::get_type() const
{
    if(f_expires == COOKIE_SESSION)
    {
        return http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION;
    }

    if(f_expires == COOKIE_DELETE
    || f_expires <= time(nullptr))
    {
        return http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE;
    }

    return http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT;
}


http_same_site_t http_cookie::get_same_site() const
{
    return f_same_site;
}


/** \brief Get the expiration date.
 *
 * This function returns the current expiration date. The date represents
 * different status of the cookie which can be determined by calling the
 * get_type() function.
 *
 * The default is an invalid cookie which means that the cookie is a
 * session cookie (lasts until the browser is closed.)
 *
 * \return The expiration date of this cookie.
 *
 * \sa set_expires()
 * \sa set_expires_in()
 * \sa set_delete()
 * \sa set_session()
 * \sa get_type()
 */
time_t http_cookie::get_expires() const
{
    return f_expires;
}


/** \brief Get the cookie domain name.
 *
 * This function retrieves the current domain name defined in the cookie.
 * In general the domain is equal to the website domain name, although it
 * may have less sub-domains than the page being visited.
 *
 * \warning
 * The domain name may be UTF-8. This function returns the punycode. If
 * you need the UTF-8 version, make sure to use the get_utf8_domain()
 * function instead.
 *
 * \return The domain defined in this cookie.
 *
 * \sa set_domain()
 * \sa get_utf8_domain()
 */
std::string const & http_cookie::get_domain() const
{
    return f_domain;
}


/** \brief Retrieve the user version of the domain name.
 *
 * This function transforms a domain name from punycode to UTF-8, which
 * is useful to then show the domain name to the user since punycode
 * domain names are pretty much unreadable.
 *
 * This function works even on non-UTF-8 domain names (example.com).
 * So you can use it either way.
 *
 * \return The UTF-8 version of the domain name.
 */
std::string http_cookie::get_utf8_domain() const
{
    if(f_domain.empty())
    {
        return std::string();
    }

    char * raw_utf8(nullptr);
    int const r(idn2_to_unicode_8z8z(f_domain.c_str(), &raw_utf8, 0));
    std::unique_ptr<char, decltype(&idn2_free)> ascii_guard(raw_utf8, &idn2_free);
    if(r != IDN2_OK || raw_utf8 == nullptr)
    {
        throw cookie_parse_exception("domain name could not be converted to UTF-8."); // LCOV_EXCL_LINE
    }

    return raw_utf8;
}


/** \brief Retrieve the path under which the cookie is valid.
 *
 * This function retrieves the current path for this cookie.
 * By default it is set to "/" which means the cookie is
 * available over the entire website. It is rarely necessary
 * to change this value.
 *
 * \return The current path for this cookie.
 *
 * \sa set_path();
 */
std::string const & http_cookie::get_path() const
{
    return f_path;
}


/** \brief Retrieved the URL decoded path.
 *
 * If you want to match the path to your environment, you probably want
 * to decoded it. This is the opposite of the encode_and_set_path()
 * function.
 *
 * \exception invalid_path
 * If the path includes invalid characters, such as a control character,
 * then this exception is raised.
 *
 * \return The decoded path.
 */
std::string http_cookie::get_path_and_decode() const
{
    std::string const result(urldecode(f_path, DECODE_FLAG_ALLOW_UTF8));
    if(!libutf8::is_valid_utf8(result, false))
    {
        throw invalid_path("cookie path includes invalid UTF-8 character sequences or control characters.");
    }

    return result;
}


/** \brief Retrieve whether the cookie is partitioned.
 *
 * This function returns the partitioned flag. Note that a partitioned
 * cookie implies a secure cookie.
 *
 * \return true if the cookie is partitioned.
 */
bool http_cookie::get_partitioned() const
{
    return f_partitioned;
}


/** \brief Retrieve whether the cookie is secure.
 *
 * This function returns whether the cookie should only travel on a
 * secure (SSL) connection.
 *
 * The default is false (cookie is visible on non-secure connections.)
 *
 * \return true if the cookie is only for secure connections, false otherwise.
 *
 * \sa set_secure();
 */
bool http_cookie::get_secure() const
{
    return f_secure;
}


/** \brief Retrieve whether the cookie is only for HTTP.
 *
 * By default cookies are visible to JavaScript and other client languages.
 * This parameter can be used to hide the content of the cookie from praying
 * eyes and only allow the data to travel between the browser and server.
 *
 * The default is false.
 *
 * \return The current HttpOnly flag status.
 *
 * \sa set_http_only();
 */
bool http_cookie::get_http_only() const
{
    return f_http_only;
}


/** \brief Retrieve whether a cookie can be shared on sub-domains or not.
 *
 * By default, cookies are marked as shareable between their Domain=... and
 * any sub-domain of that domain.
 *
 * Say you have the following Domain in a cookie:
 *
 * \code
 *    Set-Cookie: ...; Domain=api.example.com; ...
 * \endcode
 *
 * That cookie can be sent back to the server at `sub-domain.api.example.com`
 * as well as `api.example.com`.
 *
 * However, if the `Set-Cookie: ...` did not specify the `Domain=...` then
 * another request to `sub-domain.api.example.com` is not sent the cookie.
 * That specific cookie is only sent to `api.example.com`. No other domains.
 *
 * \return true if the domain is locked to the request domain.
 */
bool http_cookie::get_host_only() const
{
    return f_host_only;
}


time_t http_cookie::get_created_on() const
{
    return f_created_on;
}


time_t http_cookie::get_last_accessed_on() const
{
    return f_last_accessed_on;
}


bool http_cookie::is_valid_value(std::string const & value)
{
    // value restrictions are based on RFC6265 and RFC6265bis
    //
    //     cookie-value = *cookie-octet / ( DQUOTE *cookie-octet DQUOTE )
    //
    bool const quoted(value.length() >= 2
                   && value.front() == '"'
                   && value.back() == '"');

    std::size_t const max(value.length() - (quoted ? 1 : 0));
    for(std::size_t idx(quoted ? 1 : 0); idx < max; ++idx)
    {
        unsigned char c(value[idx]);
        if(c < '!'
        || c > '~'
        || c == '"'
        || c == ','
        || c == ';'
        || c == '\\')
        {
            return false;
        }
    }

    return true;
}


/** \brief Check the cookie for an exact match.
 *
 * When storing a cookie, we save it in a cookie jar where the key
 * is the cookie name, domain, and path. This function compares this
 * specific set of parameters. It is used to find a verify specific
 * cookie in a cookie jar.
 *
 * The \p name is case sensitive. So two cookies with the same name
 * using different case will not match (`Foo != FOO`).
 *
 * The \p domain has to be canonicalized. This means no starting
 * with a period, not include any slashes, etc. Just the sub-domains,
 * domain, and TLD. The canonicalization must also transform the
 * case to lowercase.
 *
 * The \p path is whatever was returned by the Set-Cookie or the
 * path of the request at the time the Set-Cookie was returned
 * in a response.
 *
 * \warning
 * It is expected that the cookie was already added to the cookie
 * jar or is about to be added. This means the cookie domain and
 * path are properly defined.
 *
 * \param[in] name  The name of the cookie.
 * \param[in] domain  The cookie domain.
 * \param[in] path  The path.
 *
 * \return true if the cookie is a match.
 */
bool http_cookie::key_exact_match(std::string const & name, std::string const & domain, std::string const & path) const
{
    return f_name   == name
        && f_domain == domain
        && f_path   == path;
}


/** \brief Check whether this cookie matches a key.
 *
 * When searching for a cookie to be sent to the server, you need to
 * compare the domain and the path in a way different than an exact
 * match.
 *
 * For the \p domain, we compare the cookie domain as being exactly equal
 * or the cookie domain includes sub-domains.
 *
 * For the \p path, the cookie must have a path exactly equal or the
 * cookie path is a parent.
 *
 * If the \p name is included (is not empty,) then the cookie must have
 * that name too. In most cases, this is not used when searching the
 * cookie jar which is used to find all the cookies for a given
 * domain.
 *
 * \param[in] name  The name of the cookie or pass an empty string for
 * any cookie.
 * \param[in] domain  The domain to match with. It may include sub-domains.
 */
bool http_cookie::key_match(std::string const & name, std::string const & domain, std::string const & path) const
{
//std::cerr << "--- match cookie " << f_name << "|" << f_domain << "|" << f_path
//<< " -- against " << name << "|" << domain << "|" << path << "\n";

    // check the name
    //
    if(!name.empty()
    && f_name != name)
    {
        return false;
    }

    // check the domain
    //
    if(domain.length() < f_domain.length())
    {
        return false;
    }
    if(domain.length() == f_domain.length())
    {
        if(domain != f_domain)
        {
            return false;
        }
    }
    else
    {
        if(f_host_only
        || domain[domain.length() - f_domain.length() - 1] != '.'
        || !domain.ends_with(f_domain))
        {
            return false;
        }
    }

    // check the path
    //
    if(path.length() < f_path.length())
    {
        return false;
    }
    if(path.length() == f_path.length())
    {
        if(path != f_path)
        {
            return false;
        }
    }
    else
    {
        if((f_path.back() != '/' && path[f_path.length()] != '/')
        || !path.starts_with(f_path))
        {
            return false;
        }
    }

    return true;
}


/** \brief Create a cookie read from a header line.
 *
 * This function parses a `Set-Cookie: ...` line sent to us by a server.
 * The function expects the value of the `Set-Cookie: ...` field, not
 * the entire line including the `Set-Cookie` token itself.
 *
 * The grammar is as follow:
 *
 * \code
 *     set-cookie-header = "Set-Cookie:" SP set-cookie-string
 *     set-cookie-string = cookie-pair *( ";" SP cookie-av )
 *     cookie-pair       = cookie-name "=" cookie-value
 *     cookie-name       = token
 *     cookie-value      = *cookie-octet / ( DQUOTE *cookie-octet DQUOTE )
 *     cookie-octet      = %x21 / %x23-2B / %x2D-3A / %x3C-5B / %x5D-7E
 *                           ; US-ASCII characters excluding CTLs,
 *                           ; whitespace DQUOTE, comma, semicolon,
 *                           ; and backslash
 *     token             = <token, defined in [RFC2616], Section 2.2>
 *
 *     cookie-av         = expires-av / max-age-av / domain-av /
 *                         path-av / secure-av / httponly-av /
 *                         samesite-av / extension-av
 *     expires-av        = "Expires=" sane-cookie-date
 *     sane-cookie-date  = <rfc1123-date, defined in [RFC2616], Section 3.3.1>
 *     max-age-av        = "Max-Age=" non-zero-digit *DIGIT
 *                           ; In practice, both expires-av and max-age-av
 *                           ; are limited to dates representable by the
 *                           ; user agent.
 *     non-zero-digit    = %x31-39
 *                           ; digits 1 through 9
 *     domain-av         = "Domain=" domain-value
 *     domain-value      = <subdomain>
 *                           ; defined in [RFC1034], Section 3.5, as
 *                           ; enhanced by [RFC1123], Section 2.1
 *     path-av           = "Path=" path-value
 *     path-value        = <any CHAR except CTLs or ";">
 *     secure-av         = "Secure"
 *     httponly-av       = "HttpOnly"
 *     extension-av      = <any CHAR except CTLs or ";">
 *     samesite-av       = "SameSite" BWS "=" BWS samesite-value
 *     samesite-value    = "Strict" / "Lax" / "None"
 * \endcode
 *
 * Note that the grammar must be followed to the letter for a server
 * to be supported any number of user agents. Especially, the SP just
 * after the ':' character should be viewed as an OWS (optional white
 * space) by a reader.
 *
 * \warning
 * The function calls reset() to first clear the cookie; however, if the
 * cookie has a name, then an error happens immediately and nothing is
 * changed except the error messages.
 *
 * \warning
 * If an error is detected (i.e. the parser finds `Secure=123`) then
 * it gets added to the set of error messages. If that happens, the
 * function return false and the cookie may only be partially setup
 * but to be safe it should be 100% ignored.
 *
 * \param[in] header  The Set-Cookie header value to be converted.
 *
 * \return false if the parsing generated errors; true if it worked as expected.
 */
bool http_cookie::from_set_cookie_header(std::string const & header)
{
    // do not change the name of a cookie
    //
    if(!f_name.empty())
    {
        f_error_messages = "cookie name already defined.\n";
        return false;
    }

    reset();

    parametrized_value_list parameters(header, PARAMETRIZED_VALUE_MODE_COOKIE);
    std::string const & errors(parameters.error_messages());
    if(!errors.empty())
    {
        f_error_messages += errors;
        return false;
    }

    parametrized_value::vector_t const & parts(parameters.get_parts());
    if(parts.size() != 1)
    {
        // anything?
        //
        if(parts.empty())
        {
            return false;
        }

        // only support one cookie per header
        //
        // but we cannot reach here because the PARAMETRIZED_VALUE_MODE_COOKIE
        // allows commas in values so a=b,c=d is viewed as "a" = "b,c=d"
        //
        f_error_messages = "only one cookie can be defined in a \"Set-Cookie\" header.\n";
        return false;
    }

    if(!is_valid_value(parts[0].get_value()))
    {
        f_error_messages = "cookie values are limited to visible ASCII characters except '\",;\\'.\n";
        return false;
    }

    f_name = parts[0].get_name();
    f_value = parts[0].get_value();

    bool found_max_age(false);
    bool found_domain(false);
    parametrized_value::parameters_t const & cookie_params(parts[0].get_parameters());
    for(auto const & p : cookie_params)
    {
        switch(p.f_name[0])
        {
        case 'd':
        case 'D':
            if(snapdev::compare_upper_exact_switch_string<"DOMAIN">(p.f_name))
            {
                found_domain = true;
                if(p.f_value.has_value()
                && !p.f_value.value().empty())
                {
                    try
                    {
                        set_domain(p.f_value.value());
                    }
                    catch(edhttp_exception const & e)
                    {
                        // ignore errors
                    }
                }
            }
            break;

        case 'e':
        case 'E':
            if(snapdev::compare_upper_exact_switch_string<"EXPIRES">(p.f_name))
            {
                if(p.f_value.has_value()
                && !p.f_value.value().empty()
                && !found_max_age)
                {
                    try
                    {
                        set_expires(p.f_value.value());
                    }
                    catch(edhttp_exception const & e)
                    {
                        // ignore errors
                    }
                }
            }
            break;

        case 'h':
        case 'H':
            if(snapdev::compare_upper_exact_switch_string<"HTTPONLY">(p.f_name))
            {
                set_http_only();
            }
            break;

        case 'm':
        case 'M':
            if(snapdev::compare_upper_exact_switch_string<"MAX-AGE">(p.f_name))
            {
                // Note: the RFC says:
                //
                //     max-age-av = "Max-Age=" non-zero-digit *DIGIT
                //
                // but in the wild wild world, we often see 0 or even negative
                // numbers used to delete a cookie, which makes sense and
                // as such we accept all numbers which the set_expires_in()
                // handles as expected.
                //
                std::int64_t seconds(0);
                if(p.f_value.has_value()
                && advgetopt::validator_integer::convert_string(p.f_value.value(), seconds))
                {
                    set_expires_in(seconds);
                    found_max_age = true;
                }
            }
            break;

        case 'p':
        case 'P':
            if(snapdev::compare_upper_exact_switch_string<"PATH">(p.f_name))
            {
                if(!p.f_value.has_value()
                || p.f_value.value().empty())
                {
                    set_path(std::string());
                }
                else
                {
                    try
                    {
                        set_path(p.f_value.value());
                    }
                    catch(edhttp_exception const & e)
                    {
                        set_path(std::string());
                    }
                }
            }
            else if(snapdev::compare_upper_exact_switch_string<"PARTITIONED">(p.f_name))
            {
                set_partitioned();
            }
            break;

        case 's':
        case 'S':
            if(snapdev::compare_upper_exact_switch_string<"SECURE">(p.f_name))
            {
                set_secure();
            }
            else if(snapdev::compare_upper_exact_switch_string<"SAMESITE">(p.f_name))
            {
                std::string const samesite(p.f_value.value_or(""));
                if(snapdev::compare_upper_exact_string<"STRICT">(samesite))
                {
                    set_same_site(http_same_site_t::HTTP_SAME_SITE_STRICT);
                }
                else if(snapdev::compare_upper_exact_string<"LAX">(samesite))
                {
                    set_same_site(http_same_site_t::HTTP_SAME_SITE_LAX);
                }
                else if(snapdev::compare_upper_exact_string<"NONE">(samesite))
                {
                    set_same_site(http_same_site_t::HTTP_SAME_SITE_NONE);
                }
                else
                {
                    // user's value not recognized, use the default instead
                    //
                    set_same_site(http_same_site_t::HTTP_SAME_SITE_DEFAULT);
                }
            }
            break;

        }
    }

    snapdev::NOT_USED(validate(false));

    return f_error_messages.empty();
}


/** \brief Transform the cookie for the HTTP header.
 *
 * This function transforms the cookie so it works as an HTTP header.
 * It follows the HTTP 1.1 specifications, although it never makes
 * use of the Max-Age field.
 *
 * If the parser failed and no cookie name was found (nameless cookies
 * are a thing!) then this function returns an empty string.
 *
 * \return An HTTP cookie header or an empty string.
 */
std::string http_cookie::to_set_cookie_header() const
{
    // make sure the cookie is considered valid before generating a Set-Cookie
    //
    if(validate(true) == cookie_validity_t::COOKIE_VALIDITY_INVALID)
    {
        return std::string();
    }

    // Note: the name was already checked for invalid characters
    //
    std::string result(g_name_edhttp_field_set_cookie);
    result += ": ";
    result += f_name;
    result += '=';
    http_cookie_type_t type(get_type());
    if(type != http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE)
    {
        result += f_value;
    }

    // WARNING: although spaces are technically not required after each ";"
    //          character; we include them because some user agents may not
    //          function properly at all otherwise (yeah, I know...)
    //
    switch(type)
    {
    case http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT:
        // compute date/time
        // HTTP format generates: Sun, 06 Nov 1994 08:49:37 GMT
        // (see http://tools.ietf.org/html/rfc2616#section-3.3.1)
        //
        result += "; ";
        result += g_name_edhttp_param_expires;
        result += '=';
        result += date_to_string(f_expires, date_format_t::DATE_FORMAT_HTTP);

        // Modern browsers are expected to use the Max-Age=... field
        // instead of the Expires to avoid potential date synchronization
        // problems between our server and the client
        // (see http://tools.ietf.org/html/rfc6265#section-4.1.2.2)
        //
        // TBD: although this works, we may want to know the exact
        //      intend of the person setting the expiration time and
        //      maybe use that amount (or even change our current
        //      expire to a max-age and calculate the date in Expires=...
        //      and not the one in Max-Age.)
        {
            time_t const max_age(f_expires - time(nullptr));
            if(max_age > 0)
            {
                result += "; ";
                result += g_name_edhttp_param_max_age;
                result += '=';
                result += std::to_string(max_age);
            }
        }
        break;

    case http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION:
        // no Expires / Max-Age
        break;

    case http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE:
        // no need to waste time computing that date
        //
        // also include max-age=0 which is conventional now a day even if
        // considered invalid by some clients (i.e. not starting with a
        // positive digit)
        //
        result += "; ";
        result += g_name_edhttp_param_expires;
        result += '=';
        result += g_name_edhttp_value_jan1_1970;
        result += "; ";
        result += g_name_edhttp_param_max_age;
        result += "=0";
        break;

    }

    if(!f_domain.empty())
    {
        // the domain sanity was already checked so we can save it as it here
        result += "; ";
        result += g_name_edhttp_param_domain;
        result += '=';
        result += f_domain;
    }

    if(!f_path.empty())
    {
        // the path sanity was already checked so we can save it as it here
        //
        result += "; ";
        result += g_name_edhttp_param_path;
        result += '=';
        result += f_path;
    }

    if(f_partitioned)
    {
        result += "; ";
        result += g_name_edhttp_param_partitioned;
    }

    switch(f_same_site)
    {
    case http_same_site_t::HTTP_SAME_SITE_STRICT:
    case http_same_site_t::HTTP_SAME_SITE_LAX:
    case http_same_site_t::HTTP_SAME_SITE_NONE:
        result += "; ";
        result += g_name_edhttp_param_same_site;
        result += '=';
        switch(f_same_site)
        {
        case http_same_site_t::HTTP_SAME_SITE_STRICT:
            result += g_name_edhttp_value_same_site_strict;
            break;

        case http_same_site_t::HTTP_SAME_SITE_LAX:
            result += g_name_edhttp_value_same_site_lax;
            break;

        case http_same_site_t::HTTP_SAME_SITE_NONE:
            result += g_name_edhttp_value_same_site_none;
            break;

        default: // LCOV_EXCL_LINE
            // this is not possible, but clears the warning
            //
            throw logic_error("an HTTP_SAME_SITE_... value is missing in the sub-switch."); // LCOV_EXCL_LINE

        }
        break;

    default:
        // others do not get output;
        break;

    }

    if(f_secure)
    {
        result += "; ";
        result += g_name_edhttp_param_secure;
    }

    if(f_http_only)
    {
        result += "; ";
        result += g_name_edhttp_param_http_only;
    }

    return result;
}


/** \brief Generate the Cookie header from a vector of cookies.
 *
 * This function generates a `Cookie: ...` header from the specified
 * vector of cookies. The function skips cookies that it considered invalid.
 *
 * If the list is empty or all the cookies are considered invalid, then
 * the function returns an empty string.
 *
 * Note that the function also makes sure to ignore cookies that expired.
 * (TBD: this may be redundant because the cookie jar already does that,
 * but in case you keep a list of cookies for a long time instead of
 * re-reading it from the jar, it's probably a good idea.)
 *
 * \warning
 * The list of cookies in \p cookies must be properly sorted, which the
 * cookie jar does (i.e. longer path first). This is because many clients
 * used to read the first instance of a cookie and ignore duplicates. And
 * the value of the one with the longer path is the one we really want to
 * pass along. This function does not apply that sort.
 *
 * \param[in] cookies  A vector of cookies.
 *
 * \return A string with the Cookie header.
 */
std::string to_cookie_header(http_cookie::vector_t const & cookies)
{
    std::string result;

    time_t const now(time(nullptr));
    for(auto const & c : cookies)
    {
        if(c->validate(true) != cookie_validity_t::COOKIE_VALIDITY_VALID
        || (c->get_expires() != -1 && c->get_expires() <= now))
        {
            continue;
        }

        if(result.empty())
        {
            result += g_name_edhttp_field_cookie;
            result += ": ";
        }
        else
        {
            result += "; ";
        }
        result += c->get_name();
        result += '=';
        result += c->get_value();
    }

    return result;
} // LCOV_EXCL_LINE



} // namespace edhttp
// vim: ts=4 sw=4 et
