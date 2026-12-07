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
    bool                        f_secure = false;
    bool                        f_http_only = false;
    std::string                 f_error_messages = std::string();
    std::string                 f_to_http_header_server = std::string();
    std::string                 f_to_http_header_client = std::string();
};


test_data const       g_test_data[]
{
    // many of these tests are taken from the wpt project:
    //
    //   https://github.com/web-platform-tests/wpt
    //
    {
        .f_test_name             = "Set cookie to an empty value",
        .f_input                 = "test1=;  path = /",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test1",
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = "/",
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: test1=; Path=/",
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
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: test=4",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Ignore invalid attributes after nameless cookie",
        .f_input                 = "test6=45;cool=dude",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test6",
        .f_value                 = "45",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: test6=45",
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
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "URL-encoded cookie name is not decoded",
        .f_input                 = "%74%65%73%74=20",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%74%65%73%74",
        .f_value                 = "20",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %74%65%73%74=20",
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
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: a=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "One digit test",
        .f_input                 = "3=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "3",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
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
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: #=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent",
        .f_input                 = "%=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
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
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %fb=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Percent + high letters",
        .f_input                 = "%z=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "%z",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: %z=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Circumflex accent",
        .f_input                 = "^=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "^",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: ^=value",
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
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: *=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Minus or dash",
        .f_input                 = "-=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "-",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: -=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Underscore",
        .f_input                 = "_=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "_",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: _=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Plus",
        .f_input                 = "+=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "+",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: +=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Period",
        .f_input                 = ".=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = ".",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: .=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Apostrophe",
        .f_input                 = "'=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "'",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: '=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Back tick",
        .f_input                 = "`=value",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "`",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: `=value",
        .f_to_http_header_client = std::string(),
    },
    {
        .f_test_name             = "Pipe",
        .f_input                 = "|=value;domain=.example-test.com;path=/",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "|",
        .f_value                 = "value",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example-test.com",
        .f_path                  = "/",
        .f_expires               = time_t(-1),
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: |=value; Domain=example-test.com; Path=/",
        .f_to_http_header_client = "cookie: |=value",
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
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "set-cookie: ~=value",
        .f_to_http_header_client = std::string(),
    },

    // WARNING: the expires date itself is not easily checkable
    {
        .f_test_name             = "Set cookie with \"Expires\" value containing a comma",
        .f_input                 = "test=1; Expires=Fri, 01 Jan 2038 00:00:00 GMT",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INCOMPLETE,
        .f_name                  = "test",
        .f_value                 = "1",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0, // cannot really check safely in a static data driven test
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: test=1; Expires=[^;]+; Max-Age=(34560000|34559999)/",
        .f_to_http_header_client = std::string(),
    },

    {
        .f_test_name             = "Set cookie with \"Expires\" value followed by comma",
        .f_input                 = "FOO=BAR; DOMAIN=TEST--EXAMPLE.COM; PATH=/ADMIN; MAX-AGE=3600",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "FOO",
        .f_value                 = "BAR",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "test--example.com",
        .f_path                  = "/ADMIN",
        .f_expires               = 0,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: FOO=BAR; Expires=[^;]+; Max-Age=(3600|3599); Domain=test--example.com; Path=/ADMIN/",
        .f_to_http_header_client = "cookie: FOO=BAR",
    },
    {
        .f_test_name             = "Set cookie with \"Expires\" value followed by comma",
        .f_input                 = "foo=\"bar\";path=/secret;domain=example--test.com;secure;max-age=7200",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_VALID,
        .f_name                  = "foo",
        .f_value                 = "\"bar\"",
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_PERMANENT,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = "example--test.com",
        .f_path                  = "/secret",
        .f_expires               = 0,
        .f_secure                = true,
        .f_http_only             = false,
        .f_error_messages        = std::string(),
        .f_to_http_header_server = "/set-cookie: foo=\"bar\"; Expires=[^;]+; Max-Age=(7200|7199); Domain=example--test.com; Path=/secret; Secure/",
        .f_to_http_header_client = "cookie: foo=\"bar\"",
    },
    {
        .f_test_name             = "Set cookie with \"Expires\" value followed by comma",
        .f_input                 = "foo=\"bar;hiz\";path=/secret;domain=example--test.com;secure;max-age=7200",

        .f_validate              = edhttp::cookie_validity_t::COOKIE_VALIDITY_INVALID,
        .f_name                  = std::string(),
        .f_value                 = std::string(),
        .f_type                  = edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION,
        .f_same_site             = edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN,
        .f_domain                = std::string(),
        .f_path                  = std::string(),
        .f_expires               = 0,
        .f_secure                = false,
        .f_http_only             = false,
        .f_error_messages        = "a parameter name must be a valid HTTP token.\n"
                                   "unexpected token (1) in an item list of parameters.\n"
                                   "a parameter name must be a valid HTTP token.\n",
        .f_to_http_header_server = std::string(),
        .f_to_http_header_client = std::string(),
    },


#if 0
    foo="bar;baz" -- semicolon inside quotes (note: RFC 6265 actually splits on the first ; regardless of quotes, so verify which behavior your parser implements!)
    foo=bar=baz -- = inside the value (only the first = splits name and value)
    foo = bar -- leading/trailing optional whitespace (OWS) around name and value (trimmed)
    !#$%&'*+-.^_|~=0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&'()*+-./:<=>?@[]^_{|}~ -- all valid RFC 6265 cookie-name token characters and cookie-octet value characters

          cookie: "test=2; Expires=Fri 01 Jan 2038 00:00:00 GMT, baz=qux",
          expected: "test=2",
          name: "",
        },
        {
          cookie: "test=3; Expires=Fri, 01 Jan 2038 00:00:00 GMT",
          expected: "test=3",
          name: "Set cookie with future expiration",
        },
        {
          cookie: ["test=expired; Expires=Fri, 07 Aug 2007 08:04:19 GMT", "test=4; Expires=Fri, 07 Aug 2027 08:04:19 GMT"],
          expected: "test=4",
          name: "Set expired cookie along with valid cookie",
        },
        {
          cookie: "test=5; expires=Thu, 10 Apr 1980 16:33:12 GMT",
          expected: "",
          name: "Don't set cookie with expires set in the past",
        },
        // RFC 6265 section 5.1.1 finds the day of the month, the month and the year by matching each
        // date token independently, so either ordering parses: "10 Apr 1980" and "Apr 10 1980" are
        // both valid and denote the same date. Month-first is what JavaScript's
        // Date.prototype.toString() produces, and sites pass that to document.cookie in place of
        // toUTCString(), so interoperability here is important.
        //
        // Note that only the past-expiration cases below actually distinguish a conforming
        // implementation: if the Expires attribute is ignored, the cookie is stored as a session
        // cookie and is therefore still present, so a future expiration looks identical either way.
        {
          cookie: "test=6; Expires=Fri Jan 01 2038 00:00:00 GMT",
          expected: "test=6",
          name: "Set cookie with the month before the day of the month in expires",
        },
        {
          cookie: "test=7; Expires=Thu Apr 10 1980 16:33:12 GMT",
          expected: "",
          name: "Don't set cookie with the month before the day of the month in an expires in the past",
        },
        {
          cookie: "test=8; Expires=Apr 10 1980 16:33:12 GMT",
          expected: "",
          name: "Don't set cookie with no day name and the month before the day of the month in an expires in the past",
        },
        {
          cookie: "test=9; Expires=Thu Apr 10 1980 16:33:12 GMT-0700 (Pacific Daylight Time)",
          expected: "",
          name: "Don't set cookie with an expires in the past in Date.prototype.toString() format",
        },
        {
          cookie: "test=10; Expires=Thu Apr 10 1980 16:33:12 GMT; Max-Age=1000",
          expected: "test=10",
          name: "Set cookie whose Max-Age overrides an expires in the past",
        },
        // The asctime form is also month-first, but it puts the time where Date.prototype.toString()
        // puts the year: "Thu Apr 10 16:33:12 1980". It must not be reordered as though the token
        // after the day of the month were a year, because "Fri 01 Jan 03:14:07 2038" denotes a date in
        // the past, which would drop the cookie instead of storing it.
        {
          cookie: "test=12; Expires=Fri Jan 01 03:14:07 2038",
          expected: "test=12",
          name: "Set cookie with an asctime format expires, whose time precedes the year",
        },



Basic Name & Value Variations


2. Attribute Case Variations (Secure, HttpOnly, Partitioned)
Boolean flag attributes are case-insensitive and ignore any =value if present:

    id=1; Secure
    id=1; SECURE
    id=1; secure
    id=1; sEcUrE
    id=1; HttpOnly
    id=1; HTTPONLY
    id=1; httponly
    id=1; hTtPoNlY
    id=1; Partitioned; Secure
    id=1; PARTITIONED; SECURE
    id=1; partitioned; secure
    id=1; pArTiTiOnEd; SeCuRe
    id=1; Secure=ignored; HttpOnly=also_ignored -- valueless attributes with unexpected = values (RFC 6265bis ignores the value part)

3. Domain Attribute Variations
Domain attribute names and domain values are case-insensitive, and a single leading . is stripped:

    id=1; Domain=example.com
    id=1; DOMAIN=EXAMPLE.COM
    id=1; domain=ExAmPlE.CoM
    id=1; Domain=.example.com -- single leading dot (stripped to example.com)
    id=1; domain=.SUB.EXAMPLE.COM -- leading dot + mixed case (normalized to https://example.com)
    id=1; Domain= -- empty Domain value (ignored per RFC 6265bis, falls back to host-only cookie)

4. Path Attribute Variations
Path attribute name is case-insensitive, while the path value is case-sensitive:

    id=1; Path=/
    id=1; PATH=/App/Admin -- preserves uppercase in path value
    id=1; path=/caf%C3%A9 -- percent-encoded UTF-8 path
    id=1; pAtH=/a/b/c/ -- trailing slash preserved
    id=1; Path=relative/path -- missing leading / (valid syntax; RFC 6265bis ignores it and uses default-path)
    id=1; Path= -- empty Path value (valid syntax; falls back to default-path)

5. Max-Age & Expires Variations
Attribute names are case-insensitive; Max-Age takes precedence over Expires regardless of order:

    id=1; Max-Age=3600
    id=1; MAX-AGE=0 -- immediate deletion
    id=1; max-age=-1 -- negative value (immediate deletion)
    id=1; mAx-AgE=2147483647 -- large 32-bit boundary
    id=1; Expires=Wed, 21 Oct 2026 07:28:00 GMT -- standard IMF-fixdate
    id=1; EXPIRES=Thu, 01 Jan 1970 00:00:00 GMT -- epoch deletion date
    id=1; expires=Sunday, 06-Nov-94 08:49:37 GMT -- legacy RFC 850 format (supported by RFC 6265 Section 5.1.1)
    id=1; ExPiReS=Sun Nov 6 08:49:37 1994 -- legacy ANSI C asctime() format
    id=1; Expires=Thu, 01 Jan 1970 00:00:00 GMT; Max-Age=3600 -- both present (Max-Age wins)
    id=1; Max-Age=3600; Expires=Thu, 01 Jan 1970 00:00:00 GMT -- reversed order (Max-Age still wins)

6. SameSite Attribute Variations
Both the attribute name and the SameSite value (Strict, Lax, None) are case-insensitive:

    id=1; SameSite=Strict
    id=1; SAMESITE=STRICT
    id=1; samesite=strict
    id=1; sAmEsItE=StRiCt
    id=1; SameSite=Lax
    id=1; SAMESITE=LAX
    id=1; samesite=lax
    id=1; SameSite=None; Secure
    id=1; SAMESITE=NONE; SECURE
    id=1; samesite=none; secure
    id=1; SameSite=InvalidValue -- unknown SameSite value (RFC 6265bis treats as unset/default)

7. Security Prefix Case Variations (__Host- and __Secure-)
RFC 6265bis matches prefixes case-insensitively while keeping the rest of the name case-sensitive:

    __Secure-sid=abc; Secure
    __SECURE-sid=abc; secure
    __secure-sid=abc; SECURE
    __sEcUrE-sid=abc; Secure
    __Host-sid=abc; Secure; Path=/
    __HOST-sid=abc; secure; path=/
    __host-sid=abc; SECURE; PATH=/
    __hOsT-sid=abc; Secure; Path=/

8. Attribute Ordering, Whitespace, Trailing Semicolons & Unknown Attributes

    id=1; Secure; HttpOnly; Path=/; Domain=example.com; SameSite=Lax; Max-Age=600 -- all major attributes combined
    id=1; Secure ; HttpOnly ; Path=/ -- extra spaces around ;
    id=1;Secure;HttpOnly;Path=/ -- zero spaces after ;
    id=1; Path=/; -- trailing semicolon (empty trailing attribute ignored)
    id=1; ; ; Secure; ; -- empty attributes between semicolons (ignored)
    id=1; Priority=High; UnknownAttr=123; CustomFlag; Secure -- unknown/extension attributes (must be ignored without failing the cookie)
    id=1; Path=/first; Path=/second -- duplicate attributes (RFC 6265 Section 5.3: the last valid attribute wins, so Path becomes /second)
    id=1; Max-Age=100; Max-Age=200 -- duplicate Max-Age (last one wins: 200)

#endif

// "@a", "\"a", "\"a=b"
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
                /*CATCH_REQUIRE*/(cookie->from_set_cookie_header(t.f_input));
                CATCH_REQUIRE(std::string() == cookie->get_error_messages());
            }
            else
            {
                CATCH_REQUIRE_FALSE(cookie->from_set_cookie_header(t.f_input));
                CATCH_REQUIRE(t.f_error_messages == cookie->get_error_messages());
            }

            edhttp::cookie_validity_t const validity(cookie->validate());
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
        CATCH_REQUIRE("/" == cookie.get_path()); // when we create the cookie with a name and value, we also force a valid path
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
                          "edhttp_exception: cookie value cannot include special characters, double quotes, ';', or spaces (1)."));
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
}


// vim: ts=4 sw=4 et
