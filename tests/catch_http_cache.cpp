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
 * \brief Verify the http_cache functions.
 *
 * This file implements tests to verify that the http_cache functions.
 *
 * The http_cache.h is a set of functions used to access the HTTP caches.
 * At the moment, there are three:
 *
 * 1. DNS caches to know whether a domain accepts HTTP/2 and HTTP/3
 *    connections
 * 2. Page caches where a response gets saved
 * 3. Cookie Jar that records the cookies sent back from a server
 */

// edhttp
//
#include    <edhttp/http_cache.h>

#include    <edhttp/exception.h>
#include    <edhttp/http_date.h>


// self
//
#include    "catch_main.h"


// snapdev
//
#include    <snapdev/hexadecimal_string.h>
#include    <snapdev/tokenize_string.h>
#include    <snapdev/to_lower.h>


// libaddr
//
#include    <libaddr/addr_parser.h>


// libtld
//
#include    <libtld/tld.h>


// snaplogger
//
#include    <snaplogger/message.h>


// C++
//
#include    <regex>


// C
//
#include    <string.h>



namespace
{






} // no name namespace


CATCH_TEST_CASE("http_cache_cookie_jar", "[cache][cookie]")
{
    CATCH_START_SECTION("http_cache_cookie_jar: add/get a host-only cookie (domain set by cookie jar)")
    {
        std::string v1;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v1 = "value";
            v1 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_one=" + v1 + "; max-age=2"));
            CATCH_REQUIRE_FALSE(edhttp::cache::cookie_jar::add(cookie, nullptr, true));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));
            CATCH_REQUIRE_FALSE(edhttp::cache::cookie_jar::add(cookie, request, false));
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "www.example.com", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]); // if the pointer is the same, everything else is the same
        }

        std::string v2;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v2 = "value";
            v2 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_one=" + v2 + "; max-age=2"));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/the-invasion-from-mars/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "www.example.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]); // if the pointer is the same, everything else is the same
        }

        std::string v3;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v3 = "value";
            v3 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_one=" + v3 + "; max-age=2; path=/book"));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/interstellar/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "www.example.com", "/book"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]);
        }

        std::string v4;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v4 = "value";
            v4 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_one=" + v4 + "; max-age=2; path=/"));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/lady-and-the-tramp/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "www.example.com", "/"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]);
        }

//std::cerr << "-- v1 = " << v1 << " -- v2 = " << v2 << " -- v3 = " << v3 << " -- v4 = " << v4 << "\n";
        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "www.example.com", "/book"));
            CATCH_REQUIRE(2 == list.size());
            CATCH_REQUIRE(v3 == list[0]->get_value());
            CATCH_REQUIRE(v4 == list[1]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "www.example.com", "/"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(v4 == list[0]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "www.example.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(3 == list.size());
            CATCH_REQUIRE(v2 == list[0]->get_value());
            CATCH_REQUIRE(v3 == list[1]->get_value());
            CATCH_REQUIRE(v4 == list[2]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "example.com", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(0 == list.size());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "sub-domain.www.example.com", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(0 == list.size());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", std::string(), "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(0 == list.size());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_undefined", "www.example.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(0 == list.size());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_one", "unknown.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(0 == list.size());
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_cookie_jar: add/get a cookie")
    {
        std::string v1;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v1 = "value";
            v1 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_two=" + v1 + "; max-age=2; domain=www.example.com; path=/book/snow-white-and-the-seven-dwarfs"));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "www.example.com", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]); // if the pointer is the same, everything else is the same
        }

        std::string v2;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v2 = "value";
            v2 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_two=" + v2 + "; max-age=2; domain=www.example.com; path="));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/the-invasion-from-mars/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "www.example.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]); // if the pointer is the same, everything else is the same
        }

        std::string v3;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v3 = "value";
            v3 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_two=" + v3 + "; max-age=2; domain=example.com; path=/book"));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/interstellar/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "www.example.com", "/book"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]);
        }

        std::string v4;
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            int const v(rand());
            v4 = "value";
            v4 += std::to_string(v);
            CATCH_REQUIRE(cookie->from_set_cookie_header("cj_two=" + v4 + "; max-age=2; domain=www.example.com; path=/"));
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/lady-and-the-tramp/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));

            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "www.example.com", "/"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]);
        }

//std::cerr << "-- v1 = " << v1 << " -- v2 = " << v2 << " -- v3 = " << v3 << " -- v4 = " << v4 << "\n";
        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "www.example.com", "/book"));
            CATCH_REQUIRE(2 == list.size());
            CATCH_REQUIRE(v3 == list[0]->get_value());
            CATCH_REQUIRE(v4 == list[1]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "www.example.com", "/"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(v4 == list[0]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "www.example.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(3 == list.size());
            CATCH_REQUIRE(v2 == list[0]->get_value());
            CATCH_REQUIRE(v3 == list[1]->get_value());
            CATCH_REQUIRE(v4 == list[2]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "example.com", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(v3 == list[0]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "SUB-DOMAIN.WWW.EXAMPLE.COM", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(3 == list.size());
            CATCH_REQUIRE(v1 == list[0]->get_value());
            CATCH_REQUIRE(v3 == list[1]->get_value());
            CATCH_REQUIRE(v4 == list[2]->get_value());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", std::string(), "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(0 == list.size());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_undefined", "www.example.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(0 == list.size());
        }

        {
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_two", "unknown.com", "/book/the-invasion-from-mars"));
            CATCH_REQUIRE(0 == list.size());
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_cookie_jar: add/get a __Host-cookie without all the parameters")
    {
        {
            int const v(rand());
            std::string value("value");
            value += std::to_string(v);
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("__Host-cj_three", value));
            cookie->set_domain("www.example.com");
            cookie->set_path("/bad");  // <<-- this breaks the add()
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE_FALSE(edhttp::cache::cookie_jar::add(cookie, request, true));
        }

        {
            int const v(rand());
            std::string value("value");
            value += std::to_string(v);
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("__Host-cj_three", value));
            cookie->set_domain("www.example.com");  // <<-- this breaks the add() because I do not call the set_host_only(true)
            cookie->set_path("/");
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE_FALSE(edhttp::cache::cookie_jar::add(cookie, request, true));
        }

        {
            int const v(rand());
            std::string value("value");
            value += std::to_string(v);
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("__Host-cj_three", value));
            cookie->set_path("/");
            // set_secure(true); not call
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE_FALSE(edhttp::cache::cookie_jar::add(cookie, request, true));
        }

        {
            int const v(rand());
            std::string value("value");
            value += std::to_string(v);
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("__Host-cj_three", value));
            cookie->set_domain("www.example.com");
            cookie->set_host_only(true);
            cookie->set_path("/");
            cookie->set_secure(true);
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("www.example.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("__Host-cj_three", "www.example.com", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]);
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_cookie_jar: add/get a __Secure-cookie without all the parameters")
    {
        {
            int const v(rand());
            std::string value("value");
            value += std::to_string(v);
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("__Secure-cj_four", value));
            cookie->set_domain("books.com");
            cookie->set_path("/book/snow-white-and-the-seven-dwarfs");
            // set_secure(true); not called
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("books.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE_FALSE(edhttp::cache::cookie_jar::add(cookie, request, true));
        }

        {
            int const v(rand());
            std::string value("value");
            value += std::to_string(v);
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("__Secure-cj_four", value));
            cookie->set_domain("books.com");
            cookie->set_path("/book");
            cookie->set_secure(true);
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("books.com");
            request->set_path("/book/snow-white-and-the-seven-dwarfs/index.html");
            CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));
            edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("__Secure-cj_four", "books.com", "/book/snow-white-and-the-seven-dwarfs"));
            CATCH_REQUIRE(1 == list.size());
            CATCH_REQUIRE(cookie == list[0]);
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_cookie_jar: add without path or request fails")
    {
        int const v(rand());
        std::string value("value");
        value += std::to_string(v);
        edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("cj_five", value));
        cookie->set_domain("www.example.com");
        cookie->set_path(std::string()); // the constructor defaults to "/" so we have to reset it on purpose
        CATCH_REQUIRE_FALSE(edhttp::cache::cookie_jar::add(cookie, nullptr, true));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_cookie_jar: cookie without path uses request path, but removes last '/'")
    {
        int const v(rand());
        std::string value("value");
        value += std::to_string(v);
        edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>("cj_six", value));
        edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
        request->set_host("www.example.com");
        request->set_path("/book/peter-pan/");
        CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));
        edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_six", "www.example.com", "/book/peter-pan"));
        CATCH_REQUIRE(1 == list.size());
        CATCH_REQUIRE(cookie == list[0]);
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_cookie_jar: explicit Path=... with ending '/'")
    {
        int const v(rand());
        std::string value("value");
        value += std::to_string(v);
        edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
        cookie->from_set_cookie_header("cj_seven=" + value + "; Path=/book/");
        edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
        request->set_host("www.example.com");
        request->set_path("/book/peter-pan/index.html");
        CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));
        edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_seven", "www.example.com", "/book"));
        CATCH_REQUIRE(0 == list.size());
        list = edhttp::cache::cookie_jar::get("cj_seven", "www.example.com", "/book/");
        CATCH_REQUIRE(1 == list.size());
        CATCH_REQUIRE(cookie == list[0]);
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_cookie_jar: root '/' is kept")
    {
        int const v(rand());
        std::string value("value");
        value += std::to_string(v);
        edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
        cookie->from_set_cookie_header("cj_eight=" + value + ";");
        edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
        request->set_host("www.example.com");
        request->set_path("/index.html");
        CATCH_REQUIRE(edhttp::cache::cookie_jar::add(cookie, request, true));
        edhttp::http_cookie::vector_t list(edhttp::cache::cookie_jar::get("cj_eight", "www.example.com", "/"));
        CATCH_REQUIRE(1 == list.size());
        CATCH_REQUIRE(cookie == list[0]);
    }
    CATCH_END_SECTION()
}


//CATCH_TEST_CASE("http_cache_control_error", "[cache_control][error]")
//{
//    CATCH_START_SECTION("http_cache_control_error: bad cookie name generates an exception")
//    {
//        CATCH_REQUIRE_THROWS_MATCHES(
//                  ...
//                , edhttp::cookie_parse_exception
//                , Catch::Matchers::ExceptionMessage(
//                          "edhttp_exception: cookie name cannot be empty or include a reserved character."));
//    }
//    CATCH_END_SECTION()
//}


// vim: ts=4 sw=4 et
