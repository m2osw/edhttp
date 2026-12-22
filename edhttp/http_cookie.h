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
#pragma once

// libaddr
//
#include    <libaddr/addr.h>


// C++
//
#include    <cstdint>
#include    <memory>
#include    <string>
#include    <vector>



namespace edhttp
{



constexpr time_t const                      COOKIE_MAXIMUM_TIMEOUT = 86400LL * 400LL;
constexpr time_t const                      COOKIE_SESSION         = -1;
constexpr time_t const                      COOKIE_DELETE          = 0;


enum class http_cookie_type_t
{
    HTTP_COOKIE_TYPE_PERMANENT,
    HTTP_COOKIE_TYPE_SESSION,
    HTTP_COOKIE_TYPE_DELETE,
};


enum class http_same_site_t
{
    HTTP_SAME_SITE_UNKNOWN,
    HTTP_SAME_SITE_DEFAULT,
    HTTP_SAME_SITE_STRICT,
    HTTP_SAME_SITE_LAX,
    HTTP_SAME_SITE_NONE,
};


enum class cookie_validity_t
{
    COOKIE_VALIDITY_VALID,
    COOKIE_VALIDITY_INCOMPLETE,
    COOKIE_VALIDITY_INVALID
};


class http_cookie
{
public:
    typedef std::shared_ptr<http_cookie>    pointer_t;
    typedef std::vector<pointer_t>          vector_t;

                        http_cookie();
                        http_cookie(std::string const & name, std::string const & value = "");

    void                reset();
    void                set_value(std::string const & value);
    void                set_same_site(http_same_site_t same_site);
    void                set_domain(std::string domain);
    void                set_utf8_domain(std::string const & utf8_domain);
    void                set_ip(addr::addr const & ip);
    void                set_path(std::string const & path);
    void                encode_and_set_path(std::string raw_path);
    void                set_delete();
    void                set_session();
    void                set_expires(std::string const & date_time);
    void                set_expires(time_t date_time);
    void                set_expires_in(std::int64_t seconds);
    void                set_partitioned(bool paritioned = true);
    void                set_secure(bool secure = true);
    void                set_http_only(bool http_only = true);
    void                set_host_only(bool host_only = true);
    void                set_created_on(time_t t);
    void                update_last_accessed_on();

    cookie_validity_t   validate(bool verify_completeness) const;
    std::string const & get_name() const;
    std::string const & get_value() const;
    http_cookie_type_t  get_type() const;
    http_same_site_t    get_same_site() const;
    std::string const & get_domain() const;
    std::string         get_utf8_domain() const;
    std::string const & get_path() const;
    std::string         get_path_and_decode() const;
    time_t              get_expires() const;
    bool                get_partitioned() const;
    bool                get_secure() const;
    bool                get_http_only() const;
    bool                get_host_only() const;
    time_t              get_created_on() const;
    time_t              get_last_accessed_on() const;
    std::string const & get_error_messages() const;

    bool                key_exact_match(std::string const & name, std::string const & domain, std::string const & path) const;
    bool                key_match(std::string const & name, std::string const & domain, std::string const & path) const;
    bool                from_set_cookie_header(std::string const & header);
    std::string         to_set_cookie_header() const;

    static bool         is_valid_value(std::string const & value);

private:
    std::string         f_name = std::string();         // name of the cookie
    std::string         f_value = std::string();        // the cookie value (binary buffer)
    std::string         f_domain = std::string();       // domain for which the cookie is valid
    std::string         f_path = std::string();         // path under which the cookie is valid
    time_t              f_expires = COOKIE_SESSION;     // when to expire the cookie, or COOKIE_SESSION, or COOKIE_DELETE
    http_same_site_t    f_same_site = http_same_site_t::HTTP_SAME_SITE_UNKNOWN;
    bool                f_partitioned = false;          // whether third party cookies get partitioned
    bool                f_secure = false;               // only valid on HTTPS
    bool                f_http_only = false;            // JavaScript cannot access this cookie
    bool                f_host_only = true;             // cookie only applies to f_domain exactly (no sub-domains)
    time_t              f_created_on = 0;
    time_t              f_last_accessed_on = 0;
    mutable std::string f_error_messages = std::string();
};


std::string to_cookie_header(http_cookie::vector_t const & cookies);



} // namespace edhttp
// vim: ts=4 sw=4 et
