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
#include    "edhttp/health.h"



// eventdispatcher
//
//#include    <eventdispatcher/communicator.h>
//#include    <eventdispatcher/tcp_server_connection.h>
//#include    <eventdispatcher/tcp_server_client_message_connection.h>


// snaplogger
//
//#include    <snaplogger/map_diagnostic.h>


// libaddr
//
//#include    <libaddr/addr_parser.h>


// last include
//
#include    <snapdev/poison.h>



namespace edhttp
{



bool http_server_client_handler::process_read(int s)
{
    if(f_processing_header)
    {
        ssize_t const r(read(f_buffer + f_size, sizeof(f_buffer) - f_size));
        if(r < 0)
        {
            SNAP_LOG_ERROR
                << "process_read() failed reading from socket."
                << SNAP_LOG_SEND;
            return false;
        }
        f_size += r;
        char const * end(std::find(f_buffer, f_buffer + f_size, '\n'));
        if(end == f_buffer + f_size)
        {
            // no new line found, we need more data...
            //
            if(f_size >= sizeof(f_buffer))
            {
                SNAP_LOG_ERROR
                    << "process_read() failed reading HTTP header (too large)."
                    << SNAP_LOG_SEND;
                return false;
            }
            return true;
        }
    }
}

private:
    char                        f_buffer[4096];
    std::size_t                 f_pos = 0;
    std::size_t                 f_size = 0;
    http_request::pointer_t     f_request = http_request::pointer_t();




} // namespace edhttp
// vim: ts=4 sw=4 et
