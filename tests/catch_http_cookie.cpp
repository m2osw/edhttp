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
 * \brief Verify the http_cookie class.
 *
 * This file implements tests to verify that the http_cookie class functions
 * as expected.
 */

// edhttp
//
#include    <edhttp/http_cookie.h>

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



struct test_data
{
    std::string                 f_test_name = std::string();

    // input
    //
    std::string                 f_input = std::string();

    // expected output
    //
    edhttp::cookie_validity_t   f_validate = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID;
    std::string                 f_name = std::string();
    std::string                 f_value = std::string();
    edhttp::http_cookie_type_t  f_type = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT;
    edhttp::http_same_site_t    f_same_site = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN;
    std::string                 f_domain = std::string();
    std::string                 f_path = std::string();
    time_t                      f_expires = time_t(-1);
    bool                        f_partitioned = false;
    bool                        f_secure = false;
    bool                        f_http_only = false;
    std::string                 f_error_messages = std::string();
    std::string                 f_to_http_header_server = std::string();
    std::string                 f_to_http_header_client = std::string();
};


test_data const       g_test_data[]
{
    // some of these tests were taken from the wpt project:
    //
    //   https://github.com/web-platform-tests/wpt
    //
    {
        .f_test_name             = "Set cookie to an empty value",
        .f_input                 = "test1=;  path = / ; httpONLY=really ",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test1",
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/",
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: test1=; Path=/; HttpOnly",
        .f_to_http_header_client = std::string(),
    },

    // ====================================================================
    // WARNING: in browsers, nameless cookies are still allowed!!! not here
    {
        .f_test_name             = "Set a nameless cookie (that has an = in its value)",
        .f_input                 = "=test=2",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "nameless bare items are not allowed.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Set a nameless cookie (that has multiple ='s in its value)",
        .f_input                 = "===test=2b",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "nameless bare items are not allowed.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Set a nameless cookie",
        .f_input                 = "=test2c",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "nameless bare items are not allowed.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    // ====================================================================

    {
        .f_test_name             = "Remove trailing WSP characters from the name string",
        .f_input                 = "test =3",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test",
        .f_value                 = "3",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: test=3",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Remove leading WSP characters from the name string",
        .f_input                 = "   test=4",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test",
        .f_value                 = "4",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: test=4",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Ignore invalid attributes after nameless cookie",
        .f_input                 = "test6=45;cool=dude;HTTPOnly",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test6",
        .f_value                 = "45",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: test6=45; HttpOnly",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Ignore invalid attributes after valid name (that looks like Cookie2 Version attribute)",
        .f_input                 = "$Version=1; test=7",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "$Version",
        .f_value                 = "1",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: $Version=1",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Set a cookie that has whitespace in its name",
        .f_input                 = "test test=8",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "the bare item name was expected to be followed by an equal sign (=) and a value.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Ignore cookie with empty name and empty value",
        .f_input                 = "=",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "nameless bare items are not allowed.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Ignore cookie with no name or value",
        .f_input                 = std::string(),

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Value cannot include \" character",
        .f_input                 = "test9=bad\"value; domain=example.com; path=/valid",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "cookie values are limited to visible ASCII characters except '\",;\\'.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Set-Cookie accepts a single cookie, but the commas are taken as part of the first cookie value if it's not the first character",
        .f_input                 = "cookie1=one,cookie2=two,cookie3=three",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "cookie values are limited to visible ASCII characters except '\",;\\'.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Set-Cookie accepts a single cookie, can be tested with empty values",
        .f_input                 = "empty1=,empty2=,empty3=",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "only one cookie can be defined in a \"Set-Cookie\" header.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "URL-encoded cookie name is not decoded",
        .f_input                 = "%74%65%73%74=20;pAtH=/123",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%74%65%73%74",
        .f_value                 = "20",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/123",
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %74%65%73%74=20; Path=/123",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "One letter test",
        .f_input                 = "a=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "a",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: a=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "One digit test and relative path ignored",
        .f_input                 = "3=value; Path=3",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "3",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: 3=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Dollar sign",
        .f_input                 = "$=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "$",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: $=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Exclamation mark",
        .f_input                 = "!=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "!",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: !=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Hash",
        .f_input                 = "#=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "#",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: #=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent and Path by itself ignored",
        .f_input                 = "%=value; Path",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent + digit",
        .f_input                 = "%3=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%3",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %3=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent + two digits",
        .f_input                 = "%39=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%39",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %39=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent + letter",
        .f_input                 = "%f=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%f",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %f=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent + two letters",
        .f_input                 = "%fb=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%fb",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %fb=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent + high letters and 32 bit max. max-age",
        .f_input                 = "%z=value; MAX-AGE=2147483647",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%z",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: %z=value; Expires=[^;]+ GMT; Max-Age=34560000/",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Circumflex accent with two \"Max-Age\"s",
        .f_input                 = "^=value; max-age=30; max-age=1200",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "^",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: \\^=value; Expires=[^;]+ GMT; Max-Age=(1200|1199)/",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Ampersand",
        .f_input                 = "&=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "&",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: &=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Asterisk",
        .f_input                 = "*=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "*",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: *=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Asterisk Deletion",
        .f_input                 = "*=;max-age=-1",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "*",
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(0),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: *=; Expires=Thu, 01 Jan 1970 00:00:01 GMT; Max-Age=0",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Minus or dash + unknown parameter",
        .f_input                 = "-=value; priority=high",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "-",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: -=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Underscore",
        .f_input                 = "_=value;max-age=0",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "_",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(0),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: _=; Expires=Thu, 01 Jan 1970 00:00:01 GMT; Max-Age=0",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Plus",
        .f_input                 = "+=value; httponly     ;     dOmAiN=.sub.EXAMPLE.com",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "+",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "sub.example.com",
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: +=value; Domain=sub.example.com; HttpOnly",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Period and Path without value",
        .f_input                 = ".=value;path=",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = ".",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: .=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Period and \"Expires\" with ASNI date",
        .f_input                 = ".=VALUE;expires=Sun Nov 6 08:49:37 1994",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = ".",
        .f_value                 = "VALUE",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: .=; Expires=Thu, 01 Jan 1970 00:00:01 GMT; Max-Age=0",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Apostrophe + double domain",
        .f_input                 = "'=value;domain=EXAMPLE.com;domain=",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "'",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example.com",
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: '=value; Domain=example.com",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Back tick",
        .f_input                 = "`=value;domain=;path=/a/b/c/",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "`",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/a/b/c/",
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: `=value; Path=/a/b/c/",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Pipe",
        .f_input                 = "|=value;domain=.example-test.com;path=/;max-age=3600;expires=Thu, 01 Jan 1970 00:00:00 GMT",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "|",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example-test.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: \\|=value; Expires=[^;]+ GMT; Max-Age=(3600|3599); Domain=example-test.com; Path=//",
        .f_to_http_header_client = "cookie: |=value",
    },
    {
        .f_test_name             = "Pipe with bad domain",
        .f_input                 = "|=through;domain=.-bad-.com;path=/",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "|",
        .f_value                 = "through",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/",
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: |=through; Path=/",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Tilde",
        .f_input                 = "~=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "~",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: ~=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Tilde with Max-Age and Expires, Expires is a \"delete\"",
        .f_input                 = "~=VaLuE;max-age=3600;expires=thu, 01-jan-1970 00:00:00 gmt",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "~",
        .f_value                 = "VaLuE",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: ~=VaLuE; Expires=[^;]+ GMT; Max-Age=(3600|3599)/",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "All \"weird\" characters in the name and all valid characters in value",
        .f_input                 = "!#$%&'*+-.^_|~=0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&'()*+-./:<=>?@[]^_{|}~;PaRtItIoNeD;SeCuRe",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "!#$%&'*+-.^_|~",
        .f_value                 = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&'()*+-./:<=>?@[]^_{|}~",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_partitioned           = true,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: !#$%&'*+-.^_|~=0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&'()*+-./:<=>?@[]^_{|}~; Partitioned; Secure",
        .f_to_http_header_client = std::string(),
    },

    // WARNING: the expires date itself is not easily checkable
    {
        .f_test_name             = "Set cookie with \"Expires\" value containing a comma",
        .f_input                 = "test=1; Expires=Fri, 01 Jan 2038 00:00:00 GMT; HttpOnly",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test",
        .f_value                 = "1",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0, // cannot really check safely in a static data driven test
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: test=1; Expires=[^;]+ GMT; Max-Age=(34560000|34559999); HttpOnly/",
        .f_to_http_header_client = std::string(),
    },

    {
        .f_test_name             = "Set cookie with \"Max-Age\"",
        .f_input                 = "FOO=BAR; DOMAIN=TEST--EXAMPLE.COM; PATH=/ADMIN; MAX-AGE=3600; HTTPONLY",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "FOO",
        .f_value                 = "BAR",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "test--example.com",
        .f_path                  = "/ADMIN",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: FOO=BAR; Expires=[^;]+ GMT; Max-Age=(3600|3599); Domain=test--example.com; Path=/ADMIN; HttpOnly/",
        .f_to_http_header_client = "cookie: FOO=BAR",
    },
    {
        .f_test_name             = "Set cookie with \"Max-Age\", path, domain, secure, partitioned",
        .f_input                 = "foo=\"bar\";path=/secret;domain=example--test.com;secure=ignored;max-age=7200;partitioned",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "foo",
        .f_value                 = "\"bar\"",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example--test.com",
        .f_path                  = "/secret",
        .f_expires               = 0,
        .f_partitioned           = true,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: foo=\"bar\"; Expires=[^;]+ GMT; Max-Age=(7200|7199); Domain=example--test.com; Path=/secret; Partitioned; Secure/",
        .f_to_http_header_client = "cookie: foo=\"bar\"",
    },
    { // TBD: browsers are "capable" of parsing this one; it just ignores the invalid `hiz\"` part
        .f_test_name             = "Set cookie with \"Max-Age\" value followed by comma",
        .f_input                 = "foo=\"bar;hiz\";path=/secret;domain=example--test.com;secure;max-age=7200",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "a parameter name must be a valid HTTP token.\n"
                                   "unexpected token (1) in an item list of parameters.\n"
                                   "a parameter name must be a valid HTTP token.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Set cookie value that includes an equal sign",
        .f_input                 = "foo=bar=hiz;PARTITIONED;path=/books;domain=Example.Com;secure;max-age=1000",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "foo",
        .f_value                 = "bar=hiz",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example.com",
        .f_path                  = "/books",
        .f_expires               = 0,
        .f_partitioned           = true,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: foo=bar=hiz; Expires=[^;]+ GMT; Max-Age=(1000|999); Domain=example.com; Path=/books; Partitioned; Secure/",
        .f_to_http_header_client = "cookie: foo=bar=hiz",
    },
    {
        .f_test_name             = "Set deleted cookie with \"Expires\" in the past, but not Jan 1, 19070",
        .f_input                 = "set=value;path=/;domain=eXaMpLe.cOm;eXpIrEs=Mon, 14 Aug 2006 02:34:56 -0600",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "set",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: set=; Expires=[^;]+ GMT; Max-Age=0; Domain=example.com; Path=//",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Empty \"Expires\" works",
        .f_input                 = "set=value;path=/;domain=valid.example.com;EXPIRES=",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "set",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "valid.example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: set=value; Domain=valid.example.com; Path=/",
        .f_to_http_header_client = "cookie: set=value",
    },
    {
        .f_test_name             = "\"Expires\" year of 1600 or less is ignored",
        .f_input                 = "set=value;path=/;domain=valid.example.com;Expires=31 Dec 1600 23:59:59 GMT",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "set",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "valid.example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: set=value; Domain=valid.example.com; Path=/",
        .f_to_http_header_client = "cookie: set=value",
    },
    {
        .f_test_name             = "\"Expires\" accepts 2 digit years in the future",
        .f_input                 = "set=2069;path=/;domain=future.example.com;Expires=31 Dec 69 23:59:59 GMT", // 2069

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "set",
        .f_value                 = "2069",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "future.example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: set=2069; Expires=[^;]+; Max-Age=(34560000|34559999); Domain=future.example.com; Path=//",
        .f_to_http_header_client = "cookie: set=2069",
    },
    {
        .f_test_name             = "\"Expires\" accepts 2 digit years to delete the cookie",
        .f_input                 = "set=ignore-in-output;path=/;domain=delete.example.com;Expires=7 jul 99 20:31:12 GMT",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "set",
        .f_value                 = "ignore-in-output",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "delete.example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: set=; Expires=Thu, 01 Jan 1970 00:00:01 GMT; Max-Age=0; Domain=delete.example.com; Path=/",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Invalid date in \"Expires\"",
        .f_input                 = "set=present;path=/;domain=delete.example.com;Expires=7 bad 2099 20:31:12 GMT",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "set",
        .f_value                 = "present",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "delete.example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: set=present; Domain=delete.example.com; Path=/",
        .f_to_http_header_client = "cookie: set=present",
    },
    {
        .f_test_name             = "Strict same site: LAX",
        .f_input                 = "same=site;sameSite=lax;path=/;domain=example.com;",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_LAX,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: same=site; Domain=example.com; Path=/; SameSite=Lax",
        .f_to_http_header_client = "cookie: same=site",
    },
    {
        .f_test_name             = "Strict same site: STRICT",
        .f_input                 = "same=site;SAMESITE=STRICT;path=/;domain=example.com;",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_STRICT,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: same=site; Domain=example.com; Path=/; SameSite=Strict",
        .f_to_http_header_client = "cookie: same=site",
    },
    {
        .f_test_name             = "Strict same site: NONE + SECURE",
        .f_input                 = "same=site;samesite=None;path=/;domain=example.com;secURE;",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_NONE,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: same=site; Domain=example.com; Path=/; SameSite=None; Secure",
        .f_to_http_header_client = "cookie: same=site",
    },
    {
        .f_test_name             = "Strict same site: NONE; Secure missing is an error",
        .f_input                 = "same=site;SaMeSiTe=None;path=/;domain=example.com;",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_NONE,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "'SameSite=None' cookies must also have the 'Secure' flag set.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Strict same site: NONE; Secure missing is an error",
        .f_input                 = "same=site;sAMEsITE=NONE;PATH=/;doMAin=examPle.com;SEcuRE",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_NONE,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: same=site; Domain=example.com; Path=/; SameSite=None; Secure",
        .f_to_http_header_client = "cookie: same=site",
    },
    {
        .f_test_name             = "Strict same site: NONE; Secure missing is an error",
        .f_input                 = "same=site;SameSite=laX;SameSite=none;PATH=/;doMAin=examPle.com;SEcuRE",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_NONE,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: same=site; Domain=example.com; Path=/; SameSite=None; Secure",
        .f_to_http_header_client = "cookie: same=site",
    },
    {
        .f_test_name             = "Strict same site: NONE; Secure missing is an error",
        .f_input                 = "same=site;SameSite=LaX;SameSite=;PATH=/;doMAin=examPle.com;SEcuRE",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_DEFAULT,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: same=site; Domain=example.com; Path=/; Secure",
        .f_to_http_header_client = "cookie: same=site",
    },
    {
        .f_test_name             = "Strict same site: unknown",
        .f_input                 = "same=site;SameSite=Invalid-Value;PATH=/;doMAin=examPle.com;",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "same",
        .f_value                 = "site",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_DEFAULT,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: same=site; Domain=example.com; Path=/",
        .f_to_http_header_client = "cookie: same=site",
    },
    {
        .f_test_name             = "Secure cookie not marked secure",
        .f_input                 = "__Secure-site=unsecure;doMAin=examPle.com;PATH=/;Httponly",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = "__Secure-site",
        .f_value                 = "unsecure",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = true,
        .f_error_messages        = "cookies with the '__Secure-' prefix in their name must have the 'Secure' flag set.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Secure cookie with different case and not marked secure",
        .f_input                 = "__SECURE-site=bad-name;doMAin=examPle.com;secure=for-real;PATH=/;Httponly",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "__SECURE-site",
        .f_value                 = "bad-name",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: __SECURE-site=bad-name; Domain=example.com; Path=/; Secure; HttpOnly",
        .f_to_http_header_client = "cookie: __SECURE-site=bad-name",
    },
    {
        .f_test_name             = "Host cookie not marked secure",
        .f_input                 = "__Host-site=unsecure;PATH=/;HttpOnly",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = "__Host-site",
        .f_value                 = "unsecure",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = true,
        .f_error_messages        = "cookies with the '__Host-' prefix in their name require 'Secure', 'Path=/', and no 'Domain' attribute (\"HostOnly\").\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Host cookie marked secure but without Path=/",
        .f_input                 = "__Host-site=bad-name;;secure=but path is missing;;Httponly",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = "__Host-site",
        .f_value                 = "bad-name",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = true,
        .f_error_messages        = "cookies with the '__Host-' prefix in their name require 'Secure', 'Path=/', and no 'Domain' attribute (\"HostOnly\").\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Host cookie with a domain name",
        .f_input                 = "__HOST-site=bad-name;;DOMAIN=example.com;;secure=domain is illegal;;Httponly;;Path=/",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = "__HOST-site",
        .f_value                 = "bad-name",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = true,
        .f_error_messages        = "cookies with the '__Host-' prefix in their name require 'Secure', 'Path=/', and no 'Domain' attribute (\"HostOnly\").\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Valid __Host-... cookie",
        .f_input                 = "__Host-=cool  ;  ;   secure=valid this time  ;  ;  Httponly  ; ; path=/invalid/to/valid ; ; path=/",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "__Host-",
        .f_value                 = "cool",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: __Host-=cool; Path=/; Secure; HttpOnly",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Host cookie in caps",
        .f_input                 = "__HOST-site=funky-casing;;;;secure;;Path=/;;Httponly=case can be whatever!",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "__HOST-site",
        .f_value                 = "funky-casing",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = true,
        .f_http_only             = true,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: __HOST-site=funky-casing; Path=/; Secure; HttpOnly",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Partitioned needs secure",
        .f_input                 = "s=1;partitioned;Path=/;Domain=.www.example.com",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = "s",
        .f_value                 = "1",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "www.example.com",
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = true,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "'Partitioned' cookies must also have the 'Secure' flag set.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "__Host-... cannot have a Domain, even an empty one",
        .f_input                 = "__Host-domained=done;Path=/;Domain=",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = "__Host-domained",
        .f_value                 = "done",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/",
        .f_expires               = 0,
        .f_partitioned           = false,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "cookies with the '__Host-' prefix in their name require 'Secure', 'Path=/', and no 'Domain' attribute (\"HostOnly\").\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
};



} // no name namespace


CATCH_TEST_CASE("http_cookie", "[cookie]")
{
    CATCH_START_SECTION("http_cookie: verify cookie name, value, and parameters")
    {
        for(auto const & t : g_test_data)
        {
            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());

            std::cerr << "--- cookie test: " << t.f_test_name << "\n";
            if(t.f_error_messages.empty())
            {
                bool const r(cookie->from_set_cookie_header(t.f_input));
                CATCH_REQUIRE(std::string() == cookie->get_error_messages());
                if(!cookie->get_name().empty()
                || !cookie->get_value().empty())
                {
                    CATCH_REQUIRE(r);

                    CATCH_REQUIRE_FALSE(cookie->from_set_cookie_header(t.f_input));
                }
            }
            else
            {
                CATCH_REQUIRE_FALSE(cookie->from_set_cookie_header(t.f_input));
                CATCH_REQUIRE(t.f_error_messages == cookie->get_error_messages());
            }

            edhttp::cookie_validity_t const validity(cookie->validate(true));
            if(validity != edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID)
            {
                std::cerr << "--- cookie validity error message ("
                    << static_cast<int>(validity)
                    << "): "
                    << cookie->get_error_messages();
            }
            CATCH_REQUIRE(t.f_validate == validity);
            CATCH_REQUIRE(t.f_name == cookie->get_name());
            CATCH_REQUIRE(t.f_value == cookie->get_value());
            CATCH_REQUIRE(t.f_type == cookie->get_type());
            CATCH_REQUIRE(t.f_same_site == cookie->get_same_site());
            CATCH_REQUIRE(t.f_domain == cookie->get_domain());
            CATCH_REQUIRE(t.f_path == cookie->get_path());
            if(t.f_expires == -1)
            {
                CATCH_REQUIRE(t.f_expires == cookie->get_expires());
            }
            //else -- the date very much depends on now() so skip on this one
            //{
            //    CATCH_REQUIRE(labs(time(nullptr) + t.f_expires - cookie->get_expires()) < 2);
            //}
            CATCH_REQUIRE(t.f_partitioned == cookie->get_partitioned());
            CATCH_REQUIRE(t.f_secure == cookie->get_secure());
            CATCH_REQUIRE(t.f_http_only == cookie->get_http_only());

            if(t.f_to_http_header_server.empty()
            || t.f_to_http_header_server.front() != '/'
            || t.f_to_http_header_server.back() != '/')
            {
                CATCH_REQUIRE(t.f_to_http_header_server == cookie->to_set_cookie_header());
            }
            else
            {
                std::regex r(t.f_to_http_header_server.substr(1, t.f_to_http_header_server.length() - 2));
std::cerr << "--- regex match [" << cookie->to_set_cookie_header() << "] with [" << t.f_to_http_header_server << "]\n";
                CATCH_REQUIRE(std::regex_match(cookie->to_set_cookie_header(), r));
            }

            edhttp::http_cookie::vector_t v;
            v.push_back(cookie);
            CATCH_REQUIRE(t.f_to_http_header_client == edhttp::to_cookie_header(v));

            if(!t.f_name.empty()
            && !t.f_domain.empty()
            && !t.f_path.empty())
            {
                CATCH_REQUIRE(cookie->key_exact_match(t.f_name, t.f_domain, t.f_path));
                CATCH_REQUIRE_FALSE(cookie->key_exact_match(t.f_name + "a", t.f_domain, t.f_path));
                CATCH_REQUIRE_FALSE(cookie->key_exact_match(t.f_name, t.f_domain + "a", t.f_path));
                CATCH_REQUIRE_FALSE(cookie->key_exact_match(t.f_name, t.f_domain, t.f_path + "a"));
            }
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie: verify cookie name and value set on construction, defaults, get/set")
    {
        edhttp::http_cookie cookie("name123", "standard-value");
        CATCH_REQUIRE("name123" == cookie.get_name());
        CATCH_REQUIRE("standard-value" == cookie.get_value());

        // verify defaults
        //
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION == cookie.get_type());
        CATCH_REQUIRE(edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN == cookie.get_same_site());
        CATCH_REQUIRE(std::string() == cookie.get_domain());
        CATCH_REQUIRE("/" == cookie.get_path()); // when we create the cookie with a name and value, we also force a valid path
        CATCH_REQUIRE(-1 == cookie.get_expires());
        CATCH_REQUIRE_FALSE(cookie.get_secure());
        CATCH_REQUIRE_FALSE(cookie.get_http_only());
        CATCH_REQUIRE(cookie.get_host_only()); // by default f_domain == "" so "host-only" makes sense
        CATCH_REQUIRE(0 == cookie.get_created_on());
        CATCH_REQUIRE(0 == cookie.get_last_accessed_on());
        CATCH_REQUIRE(std::string() == cookie.get_error_messages());

        cookie.set_value("another_value");
        CATCH_REQUIRE("another_value" == cookie.get_value());

        edhttp::http_same_site_t same_site_values[] =
        {
            edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
            edhttp::http_same_site_t::HTTP_SAME_SITE_DEFAULT,
            edhttp::http_same_site_t::HTTP_SAME_SITE_STRICT,
            edhttp::http_same_site_t::HTTP_SAME_SITE_LAX,
            edhttp::http_same_site_t::HTTP_SAME_SITE_NONE,
        };
        for(auto v : same_site_values)
        {
            cookie.set_same_site(v);
            CATCH_REQUIRE(v == cookie.get_same_site());
        }

        cookie.set_domain(".example.com"); // old spec required the period; not anymore
        CATCH_REQUIRE("example.com" == cookie.get_domain());

        cookie.set_path("/a/b/c");
        CATCH_REQUIRE("/a/b/c" == cookie.get_path());

        cookie.encode_and_set_path("\\city\\münchen");
        CATCH_REQUIRE("/city/m%C3%BCnchen" == cookie.get_path());
        CATCH_REQUIRE("/city/münchen" == cookie.get_path_and_decode());

        // the expiration date is how we detect the cookie type so test that
        // here along the different mode
        //
        cookie.set_delete();
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE == cookie.get_type());
        cookie.set_session();
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION == cookie.get_type());
        time_t const future(time(nullptr) + 300); // now + 5min.
        std::string const future_date(edhttp::date_to_string(future, edhttp::date_format_t::DATE_FORMAT_HTTP));
        cookie.set_expires(future_date);
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT == cookie.get_type());
        cookie.set_session();
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION == cookie.get_type());
        cookie.set_expires(future);
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT == cookie.get_type());
        CATCH_REQUIRE(future == cookie.get_expires());
        cookie.set_delete();
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE == cookie.get_type());
        cookie.set_session();
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION == cookie.get_type());
        time_t const past(time(nullptr) - 1); // date in the past
        cookie.set_expires(past);
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE == cookie.get_type());
        CATCH_REQUIRE(0 == cookie.get_expires());
        cookie.set_expires_in(300);
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT == cookie.get_type());
        time_t const clamped_limit(time(nullptr) + edhttp::COOKIE_MAXIMUM_TIMEOUT);
        cookie.set_expires_in(1000 * 86400); // 1,000 days gets clamped to 400
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT == cookie.get_type());
        time_t const clamped_date(cookie.get_expires());
        bool const clamped_worked(clamped_limit     == clamped_date
                               || clamped_limit + 1 == clamped_date);
        CATCH_REQUIRE(clamped_worked);
        cookie.set_expires_in(-100);
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_DELETE == cookie.get_type());
        CATCH_REQUIRE(0 == cookie.get_expires());

        cookie.set_secure(true);
        CATCH_REQUIRE(cookie.get_secure());
        cookie.set_secure(false);
        CATCH_REQUIRE_FALSE(cookie.get_secure());
        cookie.set_secure();
        CATCH_REQUIRE(cookie.get_secure());

        cookie.set_http_only(true);
        CATCH_REQUIRE(cookie.get_http_only());
        cookie.set_http_only(false);
        CATCH_REQUIRE_FALSE(cookie.get_http_only());
        cookie.set_http_only();
        CATCH_REQUIRE(cookie.get_http_only());

        cookie.set_host_only(true);
        CATCH_REQUIRE(cookie.get_host_only());
        cookie.set_host_only(false);
        CATCH_REQUIRE_FALSE(cookie.get_host_only());
        cookie.set_host_only();
        CATCH_REQUIRE(cookie.get_host_only());

        time_t const now(time(nullptr));
        cookie.set_created_on(now);
        CATCH_REQUIRE(now == cookie.get_created_on());

        cookie.update_last_accessed_on();
        bool const updated_date(now      == cookie.get_last_accessed_on()
                             || now + 1 == cookie.get_last_accessed_on());
        CATCH_REQUIRE(updated_date);

        // reset all back to the defaults
        //
        cookie.reset();
        CATCH_REQUIRE("name123" == cookie.get_name());
        CATCH_REQUIRE("another_value" == cookie.get_value());
        CATCH_REQUIRE(edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION == cookie.get_type());
        CATCH_REQUIRE(edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN == cookie.get_same_site());
        CATCH_REQUIRE(std::string() == cookie.get_domain());
        CATCH_REQUIRE(std::string() == cookie.get_utf8_domain());
        CATCH_REQUIRE("/" == cookie.get_path()); // when we create the cookie with a name and value, we also force a valid path
        CATCH_REQUIRE("/" == cookie.get_path_and_decode());
        CATCH_REQUIRE(-1 == cookie.get_expires());
        CATCH_REQUIRE_FALSE(cookie.get_secure());
        CATCH_REQUIRE_FALSE(cookie.get_http_only());
        CATCH_REQUIRE(cookie.get_host_only());
        CATCH_REQUIRE(0 == cookie.get_created_on());
        CATCH_REQUIRE(0 == cookie.get_last_accessed_on());
        CATCH_REQUIRE(std::string() == cookie.get_error_messages());

        cookie.set_utf8_domain("www.münchen.de");
        CATCH_REQUIRE("www.xn--mnchen-3ya.de" == cookie.get_domain());
        CATCH_REQUIRE("www.münchen.de" == cookie.get_utf8_domain());
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie: verify cookie domain can be reset with std::string()")
    {
        edhttp::http_cookie cookie("name123", "standard-value");
        CATCH_REQUIRE("name123" == cookie.get_name());
        CATCH_REQUIRE("standard-value" == cookie.get_value());

        // default is empty which implies HostOnly
        //
        CATCH_REQUIRE(std::string() == cookie.get_domain());
        CATCH_REQUIRE(cookie.get_host_only());

        // check canonicalization as we're at it
        //
        cookie.set_domain(".Example.COM");
        CATCH_REQUIRE("example.com" == cookie.get_domain());
        CATCH_REQUIRE_FALSE(cookie.get_host_only());

        cookie.set_domain(std::string());
        CATCH_REQUIRE(std::string() == cookie.get_domain());
        CATCH_REQUIRE(cookie.get_host_only());
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie: test a cookie domain name of 5 to 253 characters")
    {
        tld_info info;

        for(std::size_t length(5); length <= 253; ++length)
        {
            for(;;)
            {
                std::size_t const target(length - 4);
                std::string domain;
                while(domain.length() < target)
                {
                    if(!domain.empty() && target - domain.length() != 1)
                    {
                        domain += '.';
                    }
                    std::size_t const max_seg(std::min<std::size_t>(domain.length() < 64 ? 63 : 62, target - domain.length()));
                    std::size_t const min_seg(max_seg < 5 ? max_seg : 1);
                    domain += SNAP_CATCH2_NAMESPACE::random_string(min_seg, max_seg, SNAP_CATCH2_NAMESPACE::character_t::CHARACTER_ALPHANUMERIC);
                }
                domain += ".com";

                // there are some entrepreneurial sub-domains that are now marked
                // as deprecated (i.e. ".gb.com") and we need to retry another
                // domain name...
                //
                std::string const lowercase(snapdev::to_lower(domain));
                if(::tld(lowercase.c_str(), &info) != TLD_RESULT_SUCCESS)
                {
                    continue;
                }

//std::cerr << "--- domain length = " << domain.length() << " " << domain << "\n";
                edhttp::http_cookie cookie("valid-domain-lengths", "valid_value");
                CATCH_REQUIRE("valid-domain-lengths" == cookie.get_name());
                CATCH_REQUIRE("valid_value" == cookie.get_value());

                CATCH_REQUIRE(std::string() == cookie.get_domain());
                CATCH_REQUIRE(cookie.get_host_only());
                cookie.set_domain(domain);
                CATCH_REQUIRE(snapdev::to_lower(domain) == cookie.get_domain());
                CATCH_REQUIRE_FALSE(cookie.get_host_only());

                break;
            }
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie: test a set of cookies to verify the header")
    {
        edhttp::http_cookie::pointer_t c1(std::make_shared<edhttp::http_cookie>());
        CATCH_REQUIRE(c1->from_set_cookie_header("session=md5-password; domain=example.com; path=/"));

        edhttp::http_cookie::pointer_t c2(std::make_shared<edhttp::http_cookie>());
        CATCH_REQUIRE(c2->from_set_cookie_header("opt-out=true; domain=www.example.com; path=/author"));

        edhttp::http_cookie::pointer_t c3(std::make_shared<edhttp::http_cookie>());
        CATCH_REQUIRE(c3->from_set_cookie_header("__Host-hidden=secret; path=/; secure; httponly"));

        edhttp::http_cookie::vector_t v;
        v.push_back(c1);
        v.push_back(c2);
        v.push_back(c3);

        // the c3 is still incomplete because the default domain is not yet
        // specified
        //
        CATCH_REQUIRE("cookie: session=md5-password; opt-out=true" == edhttp::to_cookie_header(v));

        // special case where the host_only flag is false and there is not
        // domain defined; this generally doesn't happen when using the
        // class as expected
        //
        c3->set_host_only(false);
        CATCH_REQUIRE(edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID == c3->validate(false));
        CATCH_REQUIRE(edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID == c3->validate(true));

        c3->set_domain("host.example.com");
        c3->set_host_only(); // keep the hostonly set to true (i.e. it's a __Host-... cookie--the cache does that too)
        CATCH_REQUIRE("host.example.com" == c3->get_domain());
        CATCH_REQUIRE("cookie: session=md5-password; opt-out=true; __Host-hidden=secret" == edhttp::to_cookie_header(v));
    }
    CATCH_END_SECTION()
}


CATCH_TEST_CASE("http_cookie_key", "[cookie][cache]")
{
    CATCH_START_SECTION("http_cookie_key: verify exact key; modern domain name")
    {
        edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
        CATCH_REQUIRE(cookie->from_set_cookie_header("name=value; domain=www.example.com; path=/admin/secrets"));

        CATCH_REQUIRE(cookie->key_exact_match("name", "www.example.com", "/admin/secrets"));
        CATCH_REQUIRE_FALSE(cookie->key_exact_match("name1", "www.example.com", "/admin/secrets"));
        CATCH_REQUIRE_FALSE(cookie->key_exact_match("name", "www.example1.com", "/admin/secrets"));
        CATCH_REQUIRE_FALSE(cookie->key_exact_match("name", "www.example.com", "/admin1/secrets"));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_key: verify exact key; legacy domain name start with '.'")
    {
        edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
        CATCH_REQUIRE(cookie->from_set_cookie_header("name=value; domain=.Legacy.Example.COM; path=/admin/secrets"));

        CATCH_REQUIRE(cookie->key_exact_match("name", "legacy.example.com", "/admin/secrets"));
        CATCH_REQUIRE_FALSE(cookie->key_exact_match("name1", "legacy.example.com", "/admin/secrets"));
        CATCH_REQUIRE_FALSE(cookie->key_exact_match("name", "legacy.example1.com", "/admin/secrets"));
        CATCH_REQUIRE_FALSE(cookie->key_exact_match("name", "legacy.example.com", "/admin1/secrets"));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_key: verify domains with key_match()")
    {
        struct domain_t
        {
            char const *    f_test_name = nullptr;

            std::string     f_cookie_domain = std::string();
            bool            f_host_only = false;

            std::string     f_request_domain = std::string();

            bool            f_result = false;
        };

        domain_t tests[] =
        {
            {
                "exact host-only match",
                "example.com",
                true,
                "example.com",
                true,
            },
            {
                "host-only does not match sub-domains",
                "example.com",
                true,
                "www.example.com",
                false,
            },
            {
                "domain match itself",
                "example.com",
                false,
                "example.com",
                true,
            },
            {
                "cookie domain match request sub-domain",
                "example.com",
                false,
                "www.example.com",
                true,
            },
            {
                "domains are different",
                "example.com",
                false,
                "wwwexample.com",
                false,
            },
            {
                "sub-domain missing in cookie",
                "www.example.com",
                false,
                "example.com",
                false,
            },
            {
                "slightly different domains of the same length",
                "example.com",
                false,
                "exemple.com", // in French
                false,
            },
            {
                "completely different domains",
                "example.com",
                false,
                "m2osw.com",
                false,
            },
            {
                "exact same IPs",
                "127.0.0.1",
                true,
                "127.0.0.1",
                true,
            },
            {
                "different IPs; although the ends match",
                "192.168.0.1",
                true,
                "127.0.0.1",
                false,
            },
        };

//"example.com"	false	"https://example.com"	true	Valid subdomain with . boundary
//"example.com"	false	"https://example.com"	true	Valid nested subdomain with . boundary

        for(auto const & t : tests)
        {
            std::cerr << "--- verify domain: " << t.f_test_name << "\n";

            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            if(!cookie->from_set_cookie_header(
                      "name=value; domain="
                    + t.f_cookie_domain
                    + "; path=/users"))
            {
                // there are IP addresses which fail the Set-Cookie, which
                // is expected (i.e. the final result is not VALID)
                //
                addr::addr const a(addr::string_to_addr(t.f_cookie_domain));
                cookie->set_ip(a);
            }

            // this is always set to false since we have a domain in the Set-Cookie
            // but for this test we may want to have true or false
            //
            cookie->set_host_only(t.f_host_only);

            bool result(cookie->key_match("name", t.f_request_domain, "/users"));
            CATCH_REQUIRE(t.f_result == result);

            // empty name as input, ignore the name
            //
            result = cookie->key_match("", t.f_request_domain, "/users");
            CATCH_REQUIRE(t.f_result == result);
            result = cookie->key_match(std::string(), t.f_request_domain, "/users");
            CATCH_REQUIRE(t.f_result == result);

            // with the wrong name, always false
            //
            result = cookie->key_match("other", t.f_request_domain, "/users");
            CATCH_REQUIRE_FALSE(result);
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_key: verify paths with key_match()")
    {
        struct path_t
        {
            char const *    f_test_name = nullptr;
            std::string     f_cookie_path = std::string();
            std::string     f_request_path = std::string();
            bool            f_result = false;
        };

        path_t tests[] =
        {
            {
                "exact match (/ == /)",
                "/",
                "/",
                true,
            },
            {
                "prefix match (/ vs /index.html)",
                "/",
                "/index.html",
                true,
            },
            {
                "prefix match (/ vs /admin/users)",
                "/",
                "/admin/users",
                true,
            },
            {
                "exact match (/admin == /admin)",
                "/admin",
                "/admin",
                true,
            },
            {
                "same length, not a match (/users == /admin)",
                "/users",
                "/admin",
                false,
            },
            {
                "prefix match (/admin vs /admin/)",
                "/admin",
                "/admin/",
                true,
            },
            {
                "prefix match (/admin vs /admin/users)",
                "/admin",
                "/admin/users",
                true,
            },
            {
                "no match (/admin vs /adminpanel)",
                "/admin",
                "/adminpanel",
                false,
            },
            {
                "request path too short",
                "/admin",
                "/",
                false,
            },
            {
                "exact match (/admin/ == /admin/)",
                "/admin/",
                "/admin/",
                true,
            },
            {
                "expected prefix (/admin vs /admin/users)",
                "/admin",
                "/admin/users",
                true,
            },
            {
                "prefix with missing slash (/admin/ vs /admin)",
                "/admin/",
                "/admin",
                false,
            },
            {
                "prefix mismatches (/admin/ vs /adminpanel)",
                "/admin/",
                "/adminpanel",
                false,
            },
        };

        for(auto const & t : tests)
        {
            std::cerr << "--- verify path: " << t.f_test_name << "\n";

            edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
            CATCH_REQUIRE(cookie->from_set_cookie_header(
                      "name=value; domain=www.example.com; path=" + t.f_cookie_path));

            bool const result(cookie->key_match("name", "www.example.com", t.f_request_path));
            CATCH_REQUIRE(t.f_result == result);
        }
    }
    CATCH_END_SECTION()
}


CATCH_TEST_CASE("http_cookie_error", "[cookie][error]")
{
    CATCH_START_SECTION("http_cookie_error: bad cookie name generates an exception")
    {
        CATCH_REQUIRE_THROWS_MATCHES(
                  edhttp::http_cookie("bad cookie name", "random-value")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: cookie name cannot be empty or include a reserved character."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: bad cookie value generates an exception")
    {
        CATCH_REQUIRE_THROWS_MATCHES(
                  edhttp::http_cookie("cookie-name", "bad value")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: cookie values are limited to visible ASCII characters except '\",;\\'."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: bad cookie domain")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the domain of a cookie cannot just be \".\"."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: bad cookie domain")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".example.unknown")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: invalid domain name (unknown TLD--error code: 5)."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain with two periods before TLD")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".example..com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: invalid domain name (unknown TLD--error code: 4)."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain with two periods after sub-domain")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain("www..example.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: invalid domain name (unknown TLD--error code: 4)."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain with two periods after sub-domain")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain("..example.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the domain of a cookie cannot start with more than one \".\"."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain with bad byte codes")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".\xFF\xFFxemple.com") // completely invalid UTF-8
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the domain of a cookie must only include domain name compatible characters."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain with leading & trailing dots")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".example.com.")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: invalid domain name (unknown TLD--error code: 5)."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain cannot be an IP address")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain("127.0.0.1")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: invalid domain name (unknown TLD--error code: 5)."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain with bad character")
    {
        edhttp::http_cookie cookie("cookie-name", "good_value");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".ex@mple.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the domain of a cookie must only include domain name compatible characters."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain name length is limited to 253")
    {
        std::string domain;
        while(domain.length() <= 253 - 4 + 1) // +1 because it could start with a '.'
        {
            domain += '.';
            domain += SNAP_CATCH2_NAMESPACE::random_string(1, 63, SNAP_CATCH2_NAMESPACE::character_t::CHARACTER_ALPHANUMERIC);
        }
        domain += ".com";
        edhttp::http_cookie cookie("long-domain", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(domain)
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: a domain name cannot be more than 253 characters total."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: a segment in a cookie domain name is limited to 63 characters")
    {
        std::string domain;
        int const too_large(rand() % 3);
        int min_seg(1);
        int max_seg(63);
        for(int count(0); count < 3; ++count)
        {
            min_seg = count == too_large ?  64 :  1;
            max_seg = count == too_large ? 100 : 63;
            domain += '.';
            domain += SNAP_CATCH2_NAMESPACE::random_string(min_seg, max_seg, SNAP_CATCH2_NAMESPACE::character_t::CHARACTER_ALPHANUMERIC);
        }
        domain += ".com";
        edhttp::http_cookie cookie("long-domain", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(domain)
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: a domain name segment cannot be more than 63 characters long."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain name cannot start or end with a \"-\"")
    {
        edhttp::http_cookie cookie("long-domain", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain("-example.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: a domain name segment cannot start with a \"-\"."));
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".-example.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: a domain name segment cannot start with a \"-\"."));
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain("example-.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: a domain name segment cannot end with a \"-\"."));
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain(".example-.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: a domain name segment cannot end with a \"-\"."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain name cannot have -- in position 3 & 4")
    {
        edhttp::http_cookie cookie("long-domain", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain("xx--bad.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: a domain name segment cannot have two \"--\" in a row at position 3 and 4 which doesn't start with \"xn--\"."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: cookie domain name cannot include math symbols")
    {
        edhttp::http_cookie cookie("math-domain", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_domain("∑∞≠.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the domain of a cookie must only include domain name compatible characters."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set non-root path")
    {
        edhttp::http_cookie cookie("path-domain", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_path("user")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the path of a cookie must start with a '/' character."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set non-root path")
    {
        edhttp::http_cookie cookie("path-domain", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.encode_and_set_path("user")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the path of a cookie must start with a '/' character."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set path include a ';'")
    {
        edhttp::http_cookie cookie("path-semi-colon", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_path("/test/part-1;part-2")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the path of a cookie must only include ASCII characters except controls and ';'."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set non-ascii path")
    {
        edhttp::http_cookie cookie("path-semi-colon", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_path("/test/caf\xc3\xa9")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: the path of a cookie must only include ASCII characters except controls and ';'."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set UTF-8 path with a control")
    {
        for(int c(0); c < 0x20; ++c)
        {
            edhttp::http_cookie cookie("path-semi-colon", "invalid_cookie");
            std::string path("/test/caf\xc3\xa9");
            path += c;
            CATCH_REQUIRE_THROWS_MATCHES(
                      cookie.encode_and_set_path(path)
                    , edhttp::invalid_path
                    , Catch::Matchers::ExceptionMessage(
                              "edhttp_exception: a cookie path cannot contain C0 control characters."));
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set UTF-8 path with invalid UTF-8")
    {
        edhttp::http_cookie cookie("path-semi-colon", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.encode_and_set_path("/test/caf\x80\x80\x80")
                , edhttp::invalid_path
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: this cookie path includes invalid UTF-8 character sequences."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set UTF-8 path with C1 controls")
    {
        for(int c(0x80); c < 0x90; ++c)
        {
            edhttp::http_cookie cookie("path-semi-colon", "invalid_cookie");
            std::string path("/test/caf");
            path += c;
            CATCH_REQUIRE_THROWS_MATCHES(
                      cookie.encode_and_set_path(path)
                    , edhttp::invalid_path
                    , Catch::Matchers::ExceptionMessage(
                              "edhttp_exception: this cookie path includes invalid UTF-8 character sequences."));
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set invalid UTF-8 domain name")
    {
        edhttp::http_cookie cookie("domain-bad-char", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_utf8_domain("\xCC\x81.example.com")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: domain name includes invalid characters or too long a segment."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set UTF-8 domain name with too long a URI")
    {
        edhttp::http_cookie cookie("domain-too-long", "invalid_cookie");
        std::string domain;
        while(domain.length() < 253)
        {
            domain += '.';
            domain += SNAP_CATCH2_NAMESPACE::random_string(1, 63, SNAP_CATCH2_NAMESPACE::character_t::CHARACTER_ALPHANUMERIC);
        }
        domain += ".com";
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_utf8_domain(domain)
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: domain name includes invalid characters or too long a segment."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set UTF-8 domain name with too long a segment")
    {
        edhttp::http_cookie cookie("segment-too-long", "invalid_cookie");
        std::string domain("www.");
        domain += SNAP_CATCH2_NAMESPACE::random_string(64, 100, SNAP_CATCH2_NAMESPACE::character_t::CHARACTER_ALPHANUMERIC);
        domain += ".com";
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_utf8_domain(domain)
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: domain name includes invalid characters or too long a segment."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: set invalid date")
    {
        edhttp::http_cookie cookie("bad-expire", "invalid_cookie");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie.set_expires("Not a date")
                , edhttp::cookie_parse_exception
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: cookie expiration time invalid."));
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cookie_error: verify invalid UTF-8 path")
    {
        edhttp::http_cookie::pointer_t cookie(std::make_shared<edhttp::http_cookie>());
        cookie->set_path("/test/caf%80%80");
        CATCH_REQUIRE_THROWS_MATCHES(
                  cookie->get_path_and_decode()
                , edhttp::invalid_path
                , Catch::Matchers::ExceptionMessage(
                          "edhttp_exception: cookie path includes invalid UTF-8 character sequences or control characters."));
    }
    CATCH_END_SECTION()
}


// vim: ts=4 sw=4 et
