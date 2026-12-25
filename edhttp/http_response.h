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

// self
//
#include    <edhttp/http_cookie.h>
#include    <edhttp/token.h>
#include    <edhttp/utils.h>


// C++
//
#include    <map>
#include    <memory>
#include    <string>
#include    <unordered_map>



namespace edhttp
{



class http_request;


enum class http_protocol_t : std::uint8_t
{
    HTTP_PROTOCOL_UNKNOWN,

    HTTP_PROTOCOL_1_0,
    HTTP_PROTOCOL_1_1,
    HTTP_PROTOCOL_2,
    HTTP_PROTOCOL_3,
};


enum class http_response_code_t
{
    HTTP_RESPONSE_CODE_CONTINUE                        = 100, // RFC 9110, 15.2.1
	HTTP_RESPONSE_CODE_SWITCHING_PROTOCOLS             = 101, // RFC 9110, 15.2.2
	HTTP_RESPONSE_CODE_PROCESSING                      = 102, // RFC 2518, 10.1
	HTTP_RESPONSE_CODE_EARLY_HINTS                     = 103, // RFC 8297
    HTTP_RESPONSE_CODE_UPLOAD_RESUMPTION_SUPPORTED     = 104; // draft-ietf-httpbis-resumable-upload

	HTTP_RESPONSE_CODE_OK                              = 200, // RFC 9110, 15.3.1
	HTTP_RESPONSE_CODE_CREATED                         = 201, // RFC 9110, 15.3.2
	HTTP_RESPONSE_CODE_ACCEPTED                        = 202, // RFC 9110, 15.3.3
	HTTP_RESPONSE_CODE_NON_AUTHORITATIVE_INFO          = 203, // RFC 9110, 15.3.4
	HTTP_RESPONSE_CODE_NO_CONTENT                      = 204, // RFC 9110, 15.3.5
	HTTP_RESPONSE_CODE_RESET_CONTENT                   = 205, // RFC 9110, 15.3.6
	HTTP_RESPONSE_CODE_PARTIAL_CONTENT                 = 206, // RFC 9110, 15.3.7
	HTTP_RESPONSE_CODE_MULTI_STATUS                    = 207, // RFC 4918, 11.1
	HTTP_RESPONSE_CODE_ALREADY_REPORTED                = 208, // RFC 5842, 7.1
	HTTP_RESPONSE_CODE_IM_USED                         = 226, // RFC 3229, 10.4.1

	HTTP_RESPONSE_CODE_MULTIPLE_CHOICES                = 300, // RFC 9110, 15.4.1
	HTTP_RESPONSE_CODE_MOVED_PERMANENTLY               = 301, // RFC 9110, 15.4.2
	HTTP_RESPONSE_CODE_FOUND                           = 302, // RFC 9110, 15.4.3
	HTTP_RESPONSE_CODE_SEE_OTHER                       = 303, // RFC 9110, 15.4.4
	HTTP_RESPONSE_CODE_NOT_MODIFIED                    = 304, // RFC 9110, 15.4.5
	HTTP_RESPONSE_CODE_USE_PROXY                       = 305, // RFC 9110, 15.4.6
	HTTP_RESPONSE_CODE_SWITCH_PROXY                    = 306, // RFC 9110, 15.4.7 (Unused)
	HTTP_RESPONSE_CODE_TEMPORARY_REDIRECT              = 307, // RFC 9110, 15.4.8
	HTTP_RESPONSE_CODE_PERMANENT_REDIRECT              = 308, // RFC 9110, 15.4.9

	HTTP_RESPONSE_CODE_BAD_REQUEST                     = 400, // RFC 9110, 15.5.1
	HTTP_RESPONSE_CODE_UNAUTHORIZED                    = 401, // RFC 9110, 15.5.2
	HTTP_RESPONSE_CODE_PAYMENT_REQUIRED                = 402, // RFC 9110, 15.5.3
	HTTP_RESPONSE_CODE_FORBIDDEN                       = 403, // RFC 9110, 15.5.4
	HTTP_RESPONSE_CODE_NOT_FOUND                       = 404, // RFC 9110, 15.5.5
	HTTP_RESPONSE_CODE_METHOD_NOT_ALLOWED              = 405, // RFC 9110, 15.5.6
	HTTP_RESPONSE_CODE_NOT_ACCEPTABLE                  = 406, // RFC 9110, 15.5.7
	HTTP_RESPONSE_CODE_PROXY_AUTH_REQUIRED             = 407, // RFC 9110, 15.5.8
	HTTP_RESPONSE_CODE_REQUEST_TIMEOUT                 = 408, // RFC 9110, 15.5.9
	HTTP_RESPONSE_CODE_CONFLICT                        = 409, // RFC 9110, 15.5.10
	HTTP_RESPONSE_CODE_GONE                            = 410, // RFC 9110, 15.5.11
	HTTP_RESPONSE_CODE_LENGTH_REQUIRED                 = 411, // RFC 9110, 15.5.12
	HTTP_RESPONSE_CODE_PRECONDITION_FAILED             = 412, // RFC 9110, 15.5.13
	HTTP_RESPONSE_CODE_REQUEST_ENTITY_TOO_LARGE        = 413, // RFC 9110, 15.5.14
	HTTP_RESPONSE_CODE_REQUEST_URI_TOO_LONG            = 414, // RFC 9110, 15.5.15
	HTTP_RESPONSE_CODE_UNSUPPORTED_MEDIA_TYPE          = 415, // RFC 9110, 15.5.16
	HTTP_RESPONSE_CODE_REQUESTED_RANGE_NOT_SATISFIABLE = 416, // RFC 9110, 15.5.17
	HTTP_RESPONSE_CODE_EXPECTATION_FAILED              = 417, // RFC 9110, 15.5.18
	HTTP_RESPONSE_CODE_TEAPOT                          = 418, // RFC 9110, 15.5.19 (Unused)
	HTTP_RESPONSE_CODE_MISDIRECTED_REQUEST             = 421, // RFC 9110, 15.5.20
	HTTP_RESPONSE_CODE_UNPROCESSABLE_ENTITY            = 422, // RFC 9110, 15.5.21
	HTTP_RESPONSE_CODE_LOCKED                          = 423, // RFC 4918, 11.3
	HTTP_RESPONSE_CODE_FAILED_DEPENDENCY               = 424, // RFC 4918, 11.4
	HTTP_RESPONSE_CODE_TOO_EARLY                       = 425, // RFC 8470, 5.2.
	HTTP_RESPONSE_CODE_UPGRADE_REQUIRED                = 426, // RFC 9110, 15.5.22
	HTTP_RESPONSE_CODE_PRECONDITION_REQUIRED           = 428, // RFC 6585, 3
	HTTP_RESPONSE_CODE_TOO_MANY_REQUESTS               = 429, // RFC 6585, 4
	HTTP_RESPONSE_CODE_REQUEST_HEADER_FIELDS_TOO_LARGE = 431, // RFC 6585, 5
	HTTP_RESPONSE_CODE_UNAVAILABLE_FOR_LEGAL_REASONS   = 451, // RFC 7725, 3

	HTTP_RESPONSE_CODE_INTERNAL_SERVER_ERROR           = 500, // RFC 9110, 15.6.1
	HTTP_RESPONSE_CODE_NOT_IMPLEMENTED                 = 501, // RFC 9110, 15.6.2
	HTTP_RESPONSE_CODE_BAD_GATEWAY                     = 502, // RFC 9110, 15.6.3
	HTTP_RESPONSE_CODE_SERVICE_UNAVAILABLE             = 503, // RFC 9110, 15.6.4
	HTTP_RESPONSE_CODE_GATEWAY_TIMEOUT                 = 504, // RFC 9110, 15.6.5
	HTTP_RESPONSE_CODE_HTTP_VERSION_NOT_SUPPORTED      = 505, // RFC 9110, 15.6.6
	HTTP_RESPONSE_CODE_VARIANT_ALSO_NEGOTIATES         = 506, // RFC 2295, 8.1
	HTTP_RESPONSE_CODE_INSUFFICIENT_STORAGE            = 507, // RFC 4918, 11.5
	HTTP_RESPONSE_CODE_LOOP_DETECTED                   = 508, // RFC 5842, 7.2
	HTTP_RESPONSE_CODE_NOT_EXTENDED                    = 510, // RFC 2774, 7
	HTTP_RESPONSE_CODE_NETWORK_AUTHENTICATION_REQUIRED = 511, // RFC 6585, 6
};


typedef std::uint16_t           http_response_code_t; // 1XX to 5XX or 0 when undefined

constexpr http_response_code_t const    HTTP_RESPONSE_CODE_UNDEFINED = 0;


class http_response
{
public:
    typedef std::shared_ptr<http_response>              pointer_t;
    typedef std::unordered_map<std::int32_t, pointer_t> map_t; // for HTTP/2 & HTTP/3, the key is the stream identifier
    typedef std::vector<pointer_t>                      vector_t;

    std::shared_ptr<http_request>
                                get_request() const;
    std::string                 get_original_header() const;
    http_protocol_t             get_protocol() const;
    http_response_code_t        get_response_code() const;
    std::string                 get_reason_phrase() const;
    bool                        has_header(token const & name) const;
    std::string                 get_header(token const & name) const;
    //http_cookie const *         get_cookie(std::string const & name) const;
    http_cookie::vector_t const &
                                get_cookies() const;
    buffer_t const &            get_response() const;
    std::string                 get_response_as_string() const;
    bool                        is_from_cache() const;
    bool                        need_revalidation(std::shared_ptr<http_request> request, bool as_proxy) const;
    time_t                      get_date() const;

    void                        set_request(std::shared_ptr<http_request> request);
    void                        append_original_header(std::string const & header);
    void                        set_protocol(http_protocol_t protocol);
    void                        set_response_code(http_response_code_t code);
    void                        set_reason_phrase(std::string const & message);
    void                        add_header(token const & name, std::string const & value);
    void                        set_response(buffer_t const & response);
    void                        set_response(std::string const & response);
    void                        append_response(buffer_t const & chunk);
    void                        append_response(std::string const & chunk);
    void                        reserve_response(std::size_t size);
    void                        mark_as_cached();
    void                        mark_as_received();

    bool                        parse_status_line(std::string const & status_line);
    bool                        parse_header(std::string const & header);

private:
    typedef std::map<token, std::string>  header_t;

    std::shared_ptr<http_request>
                                f_request = std::shared_ptr<http_request>();
    std::string                 f_original_header = std::string();
    http_protocol_t             f_protocol = http_protocol_t::HTTP_PROTOCOL_UNKNOWN;
    bool                        f_cached = false;
    http_response_code_t        f_response_code = HTTP_RESPONSE_CODE_UNDEFINED;
    std::string                 f_reason_phrase = std::string();
    time_t                      f_response_received_date = time_t();
    header_t                    f_headers = header_t();
    http_cookie::vector_t       f_cookies = http_cookie::vector_t();
    buffer_t                    f_response = buffer_t();
};


char const *                    get_reason_phrase_by_code(http_response_code_t code);
std::string                     get_reason_phrase_by_code_message(http_response_code_t code);



} // namespace edhttp
// vim: ts=4 sw=4 et
