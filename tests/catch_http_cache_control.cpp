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
 * \brief Verify the http_cache_control class.
 *
 * This file implements tests to verify that the http_cache_control class
 * functions as expected.
 */

// edhttp
//
#include    <edhttp/http_cache_control.h>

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
    bool                        f_immutable = false;
    std::int64_t                f_max_age = edhttp::http_cache_control::IGNORE_VALUE;
    std::int64_t                f_max_stale = edhttp::http_cache_control::IGNORE_VALUE;
    std::int64_t                f_min_fresh = edhttp::http_cache_control::IGNORE_VALUE;
    bool                        f_must_revalidate = false;
    bool                        f_no_cache = false;
    bool                        f_no_store = false;
    bool                        f_no_transform = false;
    bool                        f_only_if_cached = false;
    bool                        f_private = false;
    edhttp::http_cache_control::fields_t
                                f_private_field_names = edhttp::http_cache_control::fields_t();
    bool                        f_proxy_revalidate = false;
    bool                        f_public = false;
    edhttp::http_cache_control::fields_t
                                f_revalidate_field_names = edhttp::http_cache_control::fields_t();
    std::int64_t                f_s_maxage = edhttp::http_cache_control::IGNORE_VALUE;
    edhttp::http_cache_control::tags_t
                                f_tags = edhttp::http_cache_control::tags_t();
};


test_data const       g_test_data[]
{
    {
        .f_test_name                = "Set immutable",
        .f_input                    = "immutable",

        .f_immutable                = true,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set max-age to 86400",
        .f_input                    = "max-age=86400",

        .f_immutable                = false,
        .f_max_age                  = 86400,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set max-age to an invalid value",
        .f_input                    = "max-age=bad",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set max-stale to empty--it uses 0 by default",
        .f_input                    = "max-stale",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = 0,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set max-stale to 3600",
        .f_input                    = "max-stale=3600",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = 3600,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set min-fresh to 300",
        .f_input                    = "min-fresh=300",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = 300,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set min-fresh to 300",
        .f_input                    = "min-fresh=bad",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set must-revalidate",
        .f_input                    = "must-revalidate",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = true,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set no-cache as a flag",
        .f_input                    = "no-cache",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = true,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set no-cache with field names",
        .f_input                    = "no-cache=\"X-Secret, Authentication\"",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = { "authentication", "x-secret" },
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set no-store",
        .f_input                    = "no-store",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = true,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set no-transform",
        .f_input                    = "no-transform",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = true,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set only-if-cached",
        .f_input                    = "only-if-cached",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = true,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set private as a flag",
        .f_input                    = "private",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = true,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set private with a list of fields",
        .f_input                    = "private=\"X-Secret, Authentication, Set-Cookie\"",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = { "authentication", "set-cookie", "x-secret" },
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set private with a list of separate fields",
        .f_input                    = "private=X-Secret, private=Authentication, private=Set-Cookie",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = { "authentication", "set-cookie", "x-secret" },
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set private with an empty list of fields",
        .f_input                    = "private=\"\"",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set private with just an equal sign",
        .f_input                    = "private=",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set proxy-revalidate",
        .f_input                    = "proxy-revalidate",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = true,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set public",
        .f_input                    = "public",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = true,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set s-maxage",
        .f_input                    = "s-maxage=900",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = 900,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set s-maxage",
        .f_input                    = "s-maxage=bad",

        .f_immutable                = false,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = false,
        .f_no_transform             = false,
        .f_only_if_cached           = false,
        .f_private                  = false,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set several fields plus one unknown field",
        .f_input                    = "IMMUTABLE, PRIVATE, IGNORE, NO-STORE, ONLY-IF-CACHED",

        .f_immutable                = true,
        .f_max_age                  = edhttp::http_cache_control::IGNORE_VALUE,
        .f_max_stale                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_min_fresh                = edhttp::http_cache_control::IGNORE_VALUE,
        .f_must_revalidate          = false,
        .f_no_cache                 = false,
        .f_no_store                 = true,
        .f_no_transform             = false,
        .f_only_if_cached           = true,
        .f_private                  = true,
        .f_private_field_names      = edhttp::http_cache_control::fields_t(),
        .f_proxy_revalidate         = false,
        .f_public                   = false,
        .f_revalidate_field_names   = edhttp::http_cache_control::fields_t(),
        .f_s_maxage                 = edhttp::http_cache_control::IGNORE_VALUE,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
    {
        .f_test_name                = "Set all the fields",
        .f_input                    = "Immutable, Max-Age=86400, Max-Stale=3600, Min-Fresh=72000, Must-Revalidate, "
                                      "No-Cache, No-Cache=\"Language\", No-Store, No-Transform, Only-If-Cached, Private, "
                                      "Private=\"X-Token-MD5\", Proxy-Revalidate, Public, S-Maxage=12000",

        .f_immutable                = true,
        .f_max_age                  = 86'400,
        .f_max_stale                = 3'600,
        .f_min_fresh                = 72'000,
        .f_must_revalidate          = true,
        .f_no_cache                 = true,
        .f_no_store                 = true,
        .f_no_transform             = true,
        .f_only_if_cached           = true,
        .f_private                  = true,
        .f_private_field_names      = { "x-token-md5" },
        .f_proxy_revalidate         = true,
        .f_public                   = true,
        .f_revalidate_field_names   = { "language" },
        .f_s_maxage                 = 12'000,
        .f_tags                     = edhttp::http_cache_control::tags_t(),
    },
};


void is_default(edhttp::http_cache_control const & cache_control)
{
    CATCH_REQUIRE(false == cache_control.get_immutable());
    CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == cache_control.get_max_age());
    CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == cache_control.get_max_stale());
    CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == cache_control.get_min_fresh());
    CATCH_REQUIRE(false == cache_control.get_must_revalidate());
    CATCH_REQUIRE(false == cache_control.get_no_cache());
    CATCH_REQUIRE(false == cache_control.get_no_store());
    CATCH_REQUIRE(false == cache_control.get_no_transform());
    CATCH_REQUIRE(false == cache_control.get_only_if_cached());
    CATCH_REQUIRE(false == cache_control.get_private());
    CATCH_REQUIRE(edhttp::http_cache_control::fields_t() == cache_control.get_private_field_names());
    CATCH_REQUIRE(false == cache_control.get_proxy_revalidate());
    CATCH_REQUIRE(false == cache_control.get_public());
    CATCH_REQUIRE(edhttp::http_cache_control::fields_t() == cache_control.get_revalidate_field_names());
    CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == cache_control.get_s_maxage());
    CATCH_REQUIRE(edhttp::http_cache_control::tags_t() == cache_control.get_tags());
}


void is_as_expected(test_data const & t, edhttp::http_cache_control const & cache_control)
{
    CATCH_REQUIRE(t.f_immutable == cache_control.get_immutable());
    CATCH_REQUIRE(t.f_max_age == cache_control.get_max_age());
    CATCH_REQUIRE(t.f_max_stale == cache_control.get_max_stale());
    CATCH_REQUIRE(t.f_min_fresh == cache_control.get_min_fresh());
    CATCH_REQUIRE(t.f_must_revalidate == cache_control.get_must_revalidate());
    CATCH_REQUIRE(t.f_no_cache == cache_control.get_no_cache());
    CATCH_REQUIRE(t.f_no_store == cache_control.get_no_store());
    CATCH_REQUIRE(t.f_no_transform == cache_control.get_no_transform());
    CATCH_REQUIRE(t.f_only_if_cached == cache_control.get_only_if_cached());
    CATCH_REQUIRE(t.f_private == cache_control.get_private());
    CATCH_REQUIRE(t.f_private_field_names == cache_control.get_private_field_names());
    CATCH_REQUIRE(t.f_proxy_revalidate == cache_control.get_proxy_revalidate());
    CATCH_REQUIRE(t.f_public == cache_control.get_public());
    CATCH_REQUIRE(t.f_revalidate_field_names == cache_control.get_revalidate_field_names());
    CATCH_REQUIRE(t.f_s_maxage == cache_control.get_s_maxage());
    CATCH_REQUIRE(t.f_tags == cache_control.get_tags());
}



} // no name namespace


CATCH_TEST_CASE("http_cache_control", "[cache_control]")
{
    CATCH_START_SECTION("http_cache_control: verify parsing of Control-Cache header")
    {
        for(auto const & t : g_test_data)
        {
            std::cerr << "--- cache control test: " << t.f_test_name << "\n";

            // explicitly call the from_cache_control_header() function
            {
                edhttp::http_cache_control cache_control;
                is_default(cache_control);

                cache_control.from_cache_control_header(t.f_input, false);
                is_as_expected(t, cache_control);

                cache_control.reset();
                is_default(cache_control);

                // if the above worked, using the internal flag makes no
                // differences
                //
                cache_control.from_cache_control_header(t.f_input, true);
                is_as_expected(t, cache_control);
            }

            // initialize using the constructor
            {
                edhttp::http_cache_control cache_control(t.f_input, false);
                is_as_expected(t, cache_control);

                cache_control.reset();
                is_default(cache_control);
            }
            {
                edhttp::http_cache_control cache_control(t.f_input, true);
                is_as_expected(t, cache_control);

                cache_control.reset();
                is_default(cache_control);
            }
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: verify parsing of !flag works")
    {
        edhttp::http_cache_control cache_control;

        CATCH_REQUIRE_FALSE(cache_control.get_immutable());
        cache_control.set_immutable(true);
        CATCH_REQUIRE(cache_control.get_immutable());
        cache_control.from_cache_control_header("!immutable", true);
        CATCH_REQUIRE_FALSE(cache_control.get_immutable());

        CATCH_REQUIRE_FALSE(cache_control.get_must_revalidate());
        cache_control.set_must_revalidate(true);
        CATCH_REQUIRE(cache_control.get_must_revalidate());
        cache_control.from_cache_control_header("!must-revalidate", true);
        CATCH_REQUIRE_FALSE(cache_control.get_must_revalidate());

        CATCH_REQUIRE_FALSE(cache_control.get_no_cache());
        cache_control.set_no_cache(true);
        CATCH_REQUIRE(cache_control.get_no_cache());
        cache_control.from_cache_control_header("!no-cache", true);
        CATCH_REQUIRE_FALSE(cache_control.get_no_cache());

        CATCH_REQUIRE_FALSE(cache_control.get_no_store());
        cache_control.set_no_store(true);
        CATCH_REQUIRE(cache_control.get_no_store());
        cache_control.from_cache_control_header("!no-store", true);
        CATCH_REQUIRE_FALSE(cache_control.get_no_store());

        CATCH_REQUIRE_FALSE(cache_control.get_no_transform());
        cache_control.set_no_transform(true);
        CATCH_REQUIRE(cache_control.get_no_transform());
        cache_control.from_cache_control_header("!no-transform", true);
        CATCH_REQUIRE_FALSE(cache_control.get_no_transform());

        CATCH_REQUIRE_FALSE(cache_control.get_only_if_cached());
        cache_control.set_only_if_cached(true);
        CATCH_REQUIRE(cache_control.get_only_if_cached());
        cache_control.from_cache_control_header("!only-if-cached", true);
        CATCH_REQUIRE_FALSE(cache_control.get_only_if_cached());

        CATCH_REQUIRE_FALSE(cache_control.get_private());
        cache_control.set_private(true);
        CATCH_REQUIRE(cache_control.get_private());
        cache_control.from_cache_control_header("!private", true);
        CATCH_REQUIRE_FALSE(cache_control.get_private());

        CATCH_REQUIRE_FALSE(cache_control.get_proxy_revalidate());
        cache_control.set_proxy_revalidate(true);
        CATCH_REQUIRE(cache_control.get_proxy_revalidate());
        cache_control.from_cache_control_header("!proxy-revalidate", true);
        CATCH_REQUIRE_FALSE(cache_control.get_proxy_revalidate());

        CATCH_REQUIRE_FALSE(cache_control.get_public());
        cache_control.set_public(true);
        CATCH_REQUIRE(cache_control.get_public());
        cache_control.from_cache_control_header("!public", true);
        CATCH_REQUIRE_FALSE(cache_control.get_public());

        // test a lone '!' does not clear any of the flags
        //
        cache_control.set_immutable(true);
        cache_control.set_must_revalidate(true);
        cache_control.set_no_cache(true);
        cache_control.set_no_store(true);
        cache_control.set_no_transform(true);
        cache_control.set_only_if_cached(true);
        cache_control.set_private(true);
        cache_control.set_proxy_revalidate(true);
        cache_control.set_public(true);
        cache_control.from_cache_control_header("!", true);
        CATCH_REQUIRE(cache_control.get_immutable());
        CATCH_REQUIRE(cache_control.get_must_revalidate());
        CATCH_REQUIRE(cache_control.get_no_cache());
        CATCH_REQUIRE(cache_control.get_no_store());
        CATCH_REQUIRE(cache_control.get_no_transform());
        CATCH_REQUIRE(cache_control.get_only_if_cached());
        CATCH_REQUIRE(cache_control.get_private());
        CATCH_REQUIRE(cache_control.get_proxy_revalidate());
        CATCH_REQUIRE(cache_control.get_public());
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: verify max-age clamping")
    {
        edhttp::http_cache_control cache_control;

        for(int v(-100); v <= edhttp::http_cache_control::AGE_MAXIMUM + 100; ++v)
        {
            cache_control.set_max_age(v);
            if(v < edhttp::http_cache_control::IGNORE_VALUE)
            {
                CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == cache_control.get_max_age());
            }
            else if(v > edhttp::http_cache_control::AGE_MAXIMUM)
            {
                CATCH_REQUIRE(edhttp::http_cache_control::AGE_MAXIMUM == cache_control.get_max_age());
            }
            else
            {
                CATCH_REQUIRE(v == cache_control.get_max_age());
            }

            if(v > 100 && v < edhttp::http_cache_control::AGE_MAXIMUM - 100)
            {
                v += rand() % 50;
            }
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: verify s-maxage clamping")
    {
        edhttp::http_cache_control cache_control;

        for(int v(-100); v <= edhttp::http_cache_control::AGE_MAXIMUM + 100; ++v)
        {
            cache_control.set_s_maxage(v);
            if(v < edhttp::http_cache_control::IGNORE_VALUE)
            {
                CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == cache_control.get_s_maxage());
            }
            else if(v > edhttp::http_cache_control::AGE_MAXIMUM)
            {
                CATCH_REQUIRE(edhttp::http_cache_control::AGE_MAXIMUM == cache_control.get_s_maxage());
            }
            else
            {
                CATCH_REQUIRE(v == cache_control.get_s_maxage());
            }

            if(v > 100 && v < edhttp::http_cache_control::AGE_MAXIMUM - 100)
            {
                v += rand() % 50;
            }
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: verify min-fresh clamping")
    {
        edhttp::http_cache_control cache_control;

        for(int v(-100); v <= edhttp::http_cache_control::AGE_MAXIMUM + 100; ++v)
        {
            cache_control.set_min_fresh(v);
            if(v < edhttp::http_cache_control::IGNORE_VALUE)
            {
                CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == cache_control.get_min_fresh());
            }
            else if(v > edhttp::http_cache_control::AGE_MAXIMUM)
            {
                CATCH_REQUIRE(edhttp::http_cache_control::AGE_MAXIMUM == cache_control.get_min_fresh());
            }
            else
            {
                CATCH_REQUIRE(v == cache_control.get_min_fresh());
            }

            if(v > 100 && v < edhttp::http_cache_control::AGE_MAXIMUM - 100)
            {
                v += rand() % 50;
            }
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: check the string_to_seconds() empty & overflow cases")
    {
        // empty string, we do not want 0
        //
        CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == edhttp::http_cache_control::string_to_seconds(std::string()));

        // too large
        //
        CATCH_REQUIRE(edhttp::http_cache_control::IGNORE_VALUE == edhttp::http_cache_control::string_to_seconds("10000000000"));

        // clamped
        //
        for(int i(0); i <= 20; ++i)
        {
            CATCH_REQUIRE(edhttp::http_cache_control::AGE_MAXIMUM == edhttp::http_cache_control::string_to_seconds(std::to_string(edhttp::http_cache_control::AGE_MAXIMUM + i)));
        }
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: verify that we can update max-age to a minimum")
    {
        edhttp::http_cache_control cache_control;

        // main server refresh is 1 day
        //
        cache_control.set_max_age(86'400);
        CATCH_REQUIRE(cache_control.get_max_age() == 86'400);

        // a plugin for a page, say /login, wants a max-age of 1h
        //
        cache_control.update_max_age(3'600);
        CATCH_REQUIRE(cache_control.get_max_age() == 3'600);

        // another plugin is happy with 1 week; time stays at 1h
        //
        cache_control.update_max_age(604'800);
        CATCH_REQUIRE(cache_control.get_max_age() == 3'600);

        // after a reset, the default value is ignored
        //
        cache_control.reset();
        cache_control.update_max_age(604'800);
        CATCH_REQUIRE(cache_control.get_max_age() == 604'800);

        // IGNORE_VALUE is ignored too
        //
        cache_control.update_max_age(edhttp::http_cache_control::IGNORE_VALUE);
        CATCH_REQUIRE(cache_control.get_max_age() == 604'800);

        cache_control.reset();
        cache_control.update_max_age(edhttp::http_cache_control::AGE_MAXIMUM + 100);
        CATCH_REQUIRE(cache_control.get_max_age() == edhttp::http_cache_control::AGE_MAXIMUM);
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: verify that we can update s-maxage to a minimum")
    {
        edhttp::http_cache_control cache_control;

        // main server refresh is 1 day
        //
        cache_control.set_s_maxage(86'400);
        CATCH_REQUIRE(cache_control.get_s_maxage() == 86'400);

        // a plugin for a page, say /login, wants a max-age of 1h
        //
        cache_control.update_s_maxage(3'600);
        CATCH_REQUIRE(cache_control.get_s_maxage() == 3'600);

        // another plugin is happy with 1 week; time stays at 1h
        //
        cache_control.update_s_maxage(604'800);
        CATCH_REQUIRE(cache_control.get_s_maxage() == 3'600);

        // after a reset, the default value is ignored
        //
        cache_control.reset();
        cache_control.update_s_maxage(604'800);
        CATCH_REQUIRE(cache_control.get_s_maxage() == 604'800);

        // IGNORE_VALUE is ignored too
        //
        cache_control.update_s_maxage(edhttp::http_cache_control::IGNORE_VALUE);
        CATCH_REQUIRE(cache_control.get_s_maxage() == 604'800);

        cache_control.reset();
        cache_control.update_s_maxage(edhttp::http_cache_control::AGE_MAXIMUM + 100);
        CATCH_REQUIRE(cache_control.get_s_maxage() == edhttp::http_cache_control::AGE_MAXIMUM);
    }
    CATCH_END_SECTION()

    CATCH_START_SECTION("http_cache_control: verify tag support")
    {
        edhttp::http_cache_control cache_control;

        cache_control.add_tag("image");
        CATCH_REQUIRE(cache_control.get_tags() == edhttp::http_cache_control::tags_t{ "image" });

        cache_control.add_tag("copyright");
        CATCH_REQUIRE(cache_control.get_tags() == edhttp::http_cache_control::tags_t{ "copyright", "image" });

        // we do not transform the tags in any way
        //
        // if the tags are case insensitive for a system, then you should
        // only use lowercase, but here we have no clue
        //
        cache_control.add_tag("COPYRIGHT");
        CATCH_REQUIRE(cache_control.get_tags() == edhttp::http_cache_control::tags_t{ "COPYRIGHT", "copyright", "image" });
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
