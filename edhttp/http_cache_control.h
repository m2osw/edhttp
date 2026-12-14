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

// C++
//
#include    <cstdint>
#include    <set>
#include    <string>



namespace edhttp
{


class http_cache_control
{
public:
    typedef std::set<std::string>   fields_t;
    typedef std::set<std::string>   tags_t;

    // From the newer spec, the expiration date should be at most 400 days
    // from now so we clamp the dates (in HTTP/1.1 it was 1 year)
    //
    static constexpr std::int64_t const       AGE_MAXIMUM = 400 * 24 * 60 * 60;
    static constexpr std::int64_t const       IGNORE_VALUE = -1;

                                    http_cache_control();
                                    http_cache_control(std::string const & info, bool const internal_setup);

    // general handling
    //
    void                            reset();
    void                            from_cache_control_header(std::string const & info, bool const internal_setup);

    // response only (server)
    //
    void                            set_must_revalidate(bool const must_revalidate);
    bool                            get_must_revalidate() const;

    void                            set_private(bool const private_cache);
    bool                            get_private() const;

    void                            set_proxy_revalidate(bool const proxy_revalidate);
    bool                            get_proxy_revalidate() const;

    void                            set_immutable(bool const immutable);
    bool                            get_immutable() const;

    void                            set_public(bool const public_cache);
    bool                            get_public() const;

    void                            add_revalidate_field_name(std::string const & field_name);
    fields_t const &                get_revalidate_field_names() const;

    void                            add_private_field_name(std::string const & field_name);
    fields_t const &                get_private_field_names() const;

    void                            add_tag(std::string const & tag_name);
    tags_t const &                  get_tags() const;

    // request and response (client and server)
    //
    void                            set_max_age(std::int64_t const max_age);
    void                            set_max_age(std::string const & max_age);
    void                            update_max_age(std::int64_t max_age);
    std::int64_t                    get_max_age() const;

    void                            set_no_cache(bool const no_cache);
    bool                            get_no_cache() const;

    void                            set_no_store(bool const no_store);
    bool                            get_no_store() const;

    void                            set_no_transform(bool const no_transform);
    bool                            get_no_transform() const;

    void                            set_s_maxage(std::int64_t const s_maxage);
    void                            set_s_maxage(std::string const & s_maxage);
    void                            update_s_maxage(std::int64_t s_maxage);
    std::int64_t                    get_s_maxage() const;

    // request only (client)
    //
    void                            set_max_stale(std::int64_t const max_stale);
    void                            set_max_stale(std::string const & max_stale);
    std::int64_t                    get_max_stale() const;

    void                            set_min_fresh(std::int64_t const min_fresh);
    void                            set_min_fresh(std::string const & min_fresh);
    std::int64_t                    get_min_fresh() const;

    void                            set_only_if_cached(bool const only_if_cached);
    bool                            get_only_if_cached() const;

    // utility functions
    //
    static std::int64_t             string_to_seconds(std::string const & max_age);
    static std::int64_t             minimum(std::int64_t const a, std::int64_t const b);

private:
    // in alphabetical order
    //
    bool                            f_immutable = false;
    std::int64_t                    f_max_age = IGNORE_VALUE;
    std::int64_t                    f_max_stale = IGNORE_VALUE;
    std::int64_t                    f_min_fresh = IGNORE_VALUE;
    bool                            f_must_revalidate = false;
    bool                            f_no_cache = false;
    bool                            f_no_store = false;
    bool                            f_no_transform = false;
    bool                            f_only_if_cached = false;
    bool                            f_private = false;
    fields_t                        f_private_field_names = fields_t();
    bool                            f_proxy_revalidate = false;
    bool                            f_public = false;
    fields_t                        f_revalidate_field_names = fields_t();
    std::int64_t                    f_s_maxage = IGNORE_VALUE;
    tags_t                          f_tags = tags_t();
};


} // namespace edhttp
// vim: ts=4 sw=4 et
