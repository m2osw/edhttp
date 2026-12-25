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

// advgetopt
//
//#include    <advgetopt/advgetopt.h>



namespace edhttp
{



class http_server_client_handler
{
public:

    bool                        process_read(int s);

private:
    bool                        parse_header(std::string const & header);

    char                        f_buffer[4096];
    std::size_t                 f_pos = 0;
    std::size_t                 f_size = 0;
    http_request::pointer_t     f_request = http_request::pointer_t();
};



} // namespace edhttp
// vim: ts=4 sw=4 et
