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
#include    "edhttp/http_response.h"

#include    "edhttp/exception.h"
#include    "edhttp/http_cache.h"
#include    "edhttp/http_cache_control.h"
#include    "edhttp/http_date.h"
#include    "edhttp/http_request.h"
#include    "edhttp/names.h"
#include    "edhttp/token.h"


// snaplogger
//
#include    <snaplogger/message.h>


// eventdispatcher
//
//#include    <eventdispatcher/exception.h>


// advgetopt
//
#include    <advgetopt/validator_integer.h>


// snapdev
//
#include    <snapdev/compare_switch_string.h>
//#include    <snapdev/not_reached.h>


// C++
//
#include    <algorithm>
//#include    <iostream>
//#include    <sstream>


// last include
//
#include    <snapdev/poison.h>



namespace edhttp
{



namespace
{



bool is_valid_field_value(char const * value, std::size_t length)
{
    for(std::size_t idx(0); idx < length; ++idx)
    {
        char const c(value[idx]);
        if(c != ' '
        && c != '\t'
        && (c < 0x21 || c > 0x7E))
        {
            return false;
        }
    }

    return true;
}



} // no name namespace



std::shared_ptr<http_request> http_response::get_request() const
{
    return f_request;
}


/** \brief Retrieve the entire original header.
 *
 * This function returns the original header as it was read from the source.
 * Your implementation should either call set_status_line() and add_header()
 * or make sure to call the append_original_header() function for each
 * line of raw data that your read.
 *
 * This is mainly for debug purposes since you'd have to re-parse all that
 * data to make use of it.
 *
 * \return The raw header data.
 */
std::string http_response::get_original_header() const
{
    return f_original_header;
}


http_protocol_t http_response::get_protocol() const
{
    return f_protocol;
}


http_response_code_t http_response::get_response_code() const
{
    return f_response_code;
}


/** \brief Get the HTTP reason-phrase (message in status line).
 *
 * This message is considered obsolete although if you control the
 * server you are accessing, it may be useful to check it.
 *
 * In terms of validity, it may includes a tab ('\\t') or any byte
 * from 0x20 to 0xFF except 0x7F. The bytes are likely to represent
 * ISO-8859-1 but there is no guarantees.
 *
 * The reason sent in the status line is optional. As a result this
 * function may return an empty string.
 *
 * Further, the parser is not expected to remove leading or trailing
 * spaces nor double spaces (or tabs) within the message.
 *
 * \return The HTTP reason phrase found in the status line.
 */
std::string http_response::get_reason_phrase() const
{
    return f_reason_phrase;
}


bool http_response::has_header(token const & name) const
{
    return f_headers.contains(name);
}


std::string http_response::get_header(token const & name) const
{
    auto const it(f_headers.find(name));
    if(it == f_headers.end())
    {
        return std::string();
    }
    return it->second;
}


// this was moved to the cookie_jar instead; the cookie_jar::get() will
// return all the cookies with a given name / path / domain; if you
// want the cookies of this specific response then use the get_cookies()
//
//http_cookie const * http_response::get_cookie(std::string const & name) const
//{
//    auto it(std::find_if(
//          f_cookies.begin()
//        , f_cookies.end()
//        , [&name](http_cookie const & c)
//        {
//            return c.get_name() == name;
//        }));
//
//    if(it == f_cookies.end())
//    {
//        return nullptr;
//    }
//
//    return &*it;
//}


/** \brief Get the cookies received by this response.
 *
 * This function returns a vector of cookies that were received in
 * this response. If no cookies were received this list will be empty.
 *
 * \note
 * At this time, the cookie saved here is the pointer of the cookie
 * in the cookie jar. In other words, if you receive multiple responses
 * in a raw, the last copy of the cookie is returned. In other words,
 * the value may not be what was received in this response. It may be
 * the value from another response.
 * \note
 * If this proves to be an issue, I may change that to keep the exact
 * cookie that we received and as the user of this class you'd have to
 * do a call to the cookie jar to retrieve the cookie with the most
 * current value.
 *
 * \return A vector of cookies.
 */
http_cookie::vector_t const & http_response::get_cookies() const
{
    return f_cookies;
}


/** \brief Return the body of the response.
 *
 * Assuming that you used the basic HTTP setup without streaming capability,
 * this is the full body from the server as a buffer of bytes.
 *
 * \note
 * If possible, you should try to use the buffer_t reference as to avoid
 * a copy of the body which could be really large.
 *
 * \todo
 * Implement versions that convert the data to as2js JSON, basic XML, etc.
 *
 * \return A buffer with the response body.
 */
buffer_t const & http_response::get_response() const
{
    return f_response;
}


/** \brief Retrieve the response as a string.
 *
 * This is similar to the get_response() function above, except that it
 * gets converted into a string. Note that means it returns a copy of
 * the data. So it is better to use the get_response() reference if you
 * can.
 *
 * \todo
 * Look at using a string_view instead.
 *
 * \return A string with the response body.
 */
std::string http_response::get_response_as_string() const
{
    return std::string(reinterpret_cast<char const *>(f_response.data()), f_response.size());
}


bool http_response::is_from_cache() const
{
    return f_cached;
}


bool http_response::need_revalidation(http_request::pointer_t request, bool as_proxy) const
{
    std::int64_t            max_age(-1);
    http_cache_control      cache_control;

    std::string const cache_control_header(get_header(g_name_edhttp_field_cache_control));
    if(!cache_control_header.empty())
    {
        // if private, then proxies cannot cache those anyway
        //
        cache_control.from_cache_control_header(cache_control_header, false);
        if(as_proxy && cache_control.get_private())
        {
            return true;
        }

        // must revalidate every time?
        //
        if(cache_control.get_no_cache())
        {
            return true;
        }

        // expired?
        //
        if(as_proxy)
        {
            max_age = cache_control.get_s_maxage();
        }
        if(max_age == -1)
        {
            max_age = cache_control.get_max_age();
        }
    }

    time_t const date(get_date());
    if(max_age == -1)
    {
        std::string const expires_header(get_header(g_name_edhttp_field_expires));
        if(!expires_header.empty())
        {
            time_t const expires(string_to_date(expires_header));
            if(expires > 0
            && date > 0)
            {
                max_age = std::max<time_t>(0, expires - date);
            }
        }
    }

    // no expiration date, use 10% of "now - last-modified" if that
    // field exists
    //
    time_t const now(time(nullptr));
    if(max_age == -1)
    {
        std::string const last_modified_header(get_header(g_name_edhttp_field_last_modified));
        if(!last_modified_header.empty())
        {
            time_t const last_modified(string_to_date(last_modified_header));
            if(last_modified > 0
            && last_modified < now)
            {
                max_age = std::max<time_t>(0, (date - last_modified) * 10 / 100);
            }
        }
    }
    if(max_age == -1)
    {
        // still no date; use our own default
        //
        max_age = http_cache_control::AGE_MAXIMUM;
    }

    // the request may accept stale data with a min-fresh header
    std::int64_t min_fresh(0);
    {
        std::string const min_fresh_header(request->get_header(g_name_edhttp_field_min_fresh));
        if(!min_fresh_header.empty())
        {
            snapdev::NOT_USED(advgetopt::validator_integer::convert_string(min_fresh_header, min_fresh));
        }
    }

    if(date + max_age <= now)
    {
        return false;
    }

    // must revalidate?
    //
    if((as_proxy && cache_control.get_proxy_revalidate())
    || cache_control.get_must_revalidate())
    {
        return true;
    }

    // if the must-revalidate is not set in the cached response, then we
    // may be able to serve stale data if allowed by the request
    {
        std::string const max_stale_header(request->get_header(g_name_edhttp_field_max_stale));
        if(!max_stale_header.empty())
        {
            std::int64_t max_stale(0);
            if(advgetopt::validator_integer::convert_string(max_stale_header, max_stale))
            {
                if(date + max_age <= now + max_stale)
                {
                    return false;
                }
            }
        }
    }

    return true;
}


/** \brief Retrieve the `Date` header.
 *
 * This function retrieves the `Date` header and converts it to a time_t
 * value. The `Date` is marked as a required field for responses returning
 * a status code between 200 and 499 because those may be cached.
 *
 * Still, if a server does not have access to a clock, it is not required
 * to send a `Date` header. For that reason, we have a fallback which is
 * the date when the response was received.
 *
 * \return The date when this response was built or received.
 */
time_t http_response::get_date() const
{
    std::string const date_header(get_header(g_name_edhttp_field_date));
    if(!date_header.empty())
    {
        time_t const date(string_to_date(date_header));
        if(date != -1)
        {
            return date;
        }
    }

    return f_response_received_date;
}


void http_response::set_request(std::shared_ptr<http_request> request)
{
    f_request = request;
}


/** \brief Record all the header lines.
 *
 * This function appends a raw line of header from the original input.
 * If you use the set_status_line() and add_header() then you will get
 * this automatically filled up.
 *
 * Each line is terminated by "\\r\\n".
 *
 * \param[in] header  One line of header.
 */
void http_response::append_original_header(std::string const & header)
{
    f_original_header += header;
    f_original_header += "\r\n";
}


void http_response::set_protocol(http_protocol_t protocol)
{
    f_protocol = protocol;
}


void http_response::set_response_code(http_response_code_t code)
{
    f_response_code = code;
}


void http_response::set_reason_phrase(std::string const & message)
{
    f_reason_phrase = message;
}


void http_response::add_header(token const & name, std::string const & value)
{
std::cerr << "--- add header \"" << name << "\" = \"" << value << "\"\n";
    if(!is_token(name))
    {
        throw invalid_token("the name of a header must be a valid token.");
    }
    if(!is_valid_field_value(value.c_str(), value.length()))
    {
        throw invalid_parameter("the value of a header cannot include control characters, except a tab, and only characters under 127 (ASCII).");
    }

    if(compare_tokens("set-cookie", name) == 0)
    {
std::cerr << "--- found a set-cookie....\n";
        http_cookie::pointer_t cookie(std::make_shared<http_cookie>());
        if(cookie->from_set_cookie_header(value))
        {
            // we ignore the returned value, if the add fails, the cookie
            // is ignored which is a valid behavior in HTTP; also the
            // add() function already logs an error message
            //
std::cerr << "--- got cookie \"" << cookie->get_name() << "\"\n";
            cookie = cache::cookie_jar::add(cookie, f_request);
            if(cookie != nullptr)
            {
                f_cookies.push_back(cookie);
            }
        }
        else
        {
            SNAP_LOG_ERROR
                << "cookie value could not be parsed: "
                << cookie->get_error_messages()
                << " (input was: \""
                << value
                << "\")."
                << SNAP_LOG_SEND;
std::cerr << "--- cookie parsing failed!!!\n";
        }
    }
    else if(f_headers.contains(name))
    {
        // the following well defined headers cannot be duplicated
        //
        if(compare_tokens(g_name_edhttp_field_content_length, name) == 0
        || compare_tokens(g_name_edhttp_field_content_location, name) == 0
        || compare_tokens(g_name_edhttp_field_content_range, name) == 0
        || compare_tokens(g_name_edhttp_field_content_type, name) == 0
        || compare_tokens(g_name_edhttp_field_etag, name) == 0
        || compare_tokens(g_name_edhttp_field_location, name) == 0
        || compare_tokens(g_name_edhttp_field_strict_transport_security, name) == 0
        || compare_tokens(g_name_edhttp_field_transfer_encoding, name) == 0)
        {
            throw duplicate_header("header \"" + name + "\" cannot be set more than once.");
        }

        // otherwise, we can just add to the list of values
        //
        f_headers[name] += ',';
        f_headers[name] += value;
    }
    else
    {
        f_headers[name] = value;
    }
}


/** \brief Set the response body.
 *
 * The HTTP request may return a body. If that's the case, then it is saved
 * using this function.
 *
 * If you receive the body in chunks, you may want to use the
 * append_response() instead. The set_response() clears any already existing
 * response.
 *
 * \param[in] response  The response to save in this http_response object.
 *
 * \sa append_response()
 */
void http_response::set_response(buffer_t const & response)
{
    f_response = response;
}


void http_response::set_response(std::string const & response)
{
    f_response.resize(response.length());
    std::copy(response.begin(), response.end(), f_response.begin());
}


/** \brief Append a chunk of the response to the response buffer.
 *
 * This function adds a chunk of data to the existing response. If you need
 * to reset the response first, do set_response(std::string()).
 *
 * \param[in] chunk  A part of the response.
 *
 * \sa set_response()
 */
void http_response::append_response(buffer_t const & chunk)
{
    f_response.insert(f_response.end(), chunk.begin(), chunk.end());
}


void http_response::append_response(std::string const & chunk)
{
    f_response.insert(f_response.end(), chunk.begin(), chunk.end());
}


/** \brief Reserve space for the response.
 *
 * If you know the size of the response (i.e. got a Content-Length) then
 * you can reserve the space ahead of time and still read the data in
 * chunk.
 */
void http_response::reserve_response(std::size_t size)
{
    f_response.reserve(size);
}


void http_response::mark_as_cached()
{
    f_cached = true;
}


/** \brief Mark the response as received.
 *
 * Whenever a response is considered received, this function must be
 * called so that way we can record the date when that happened. This
 * date may later be used to compute the age of the data and thus
 * determine whether it has to be considered stale or not.
 *
 * Only the first call has an effect. Further call do nothing.
 *
 * \sa get_date()
 */
void http_response::mark_as_received()
{
    if(f_response_received_date == time_t())
    {
        f_response_received_date = time(nullptr);
    }
}


/** \brief Parse the status line of an HTTP/1.x response.
 *
 * This function checks the specified \p status_line parameter and parses
 * it as an HTTP status line.
 *
 * \code
 *     status-line   = HTTP-version SP status-code SP [ reason-phrase ]
 *
 *     HTTP-version  = HTTP-name "/" DIGIT "." DIGIT
 *     HTTP-name     = %s"HTTP"
 *
 *     status-code   = 3DIGIT
 *
 *     reason-phrase = 1*( HTAB / SP / VCHAR / obs-text )
 *
 *     DIGIT         = %x30-39      ; 0-9
 *     HTAB          = %x09         ; horizontal tab
 *     obs-text      = %x80-FF
 *     SP            = %x20         ; space
 *     VCHAR         = %x21-7E      ; visible character
 * \endcode
 *
 * In most likelihood, this is version 1.1. The function only accepts
 * versions 1.1 and 1.0.
 *
 * The function saves the protocol version which you can then get with
 * get_protocol(). The response code (the 3 digits) can be retrieved
 * with the get_response_code() function. The reason phrase, which is
 * not really trustworthy, can be retrieved with get_reason_phrase().
 * The input is also saved as one line and can be retrieved with
 * get_original_header(). That happens only if the function returns true.
 *
 * \warning
 * We do not actually accept the obs-text defined above. This is clearly
 * marked as obsolete for many reasons (i.e. the encoding would not be
 * known and it can end up being a security risk).
 *
 * \param[in] status_line  This is expected to be an HTTP status line.
 *
 * \return true if the status line was considered valid and was saved.
 */
bool http_response::parse_status_line(std::string const & status_line)
{
    // HTTP / DIGIT . DIGIT SP 3DIGIT SP is 13 characters exactly
    //
    // the SP before the optional reason phrase is mandatory
    //
    if(status_line.length() < 13)
    {
        return false;
    }

    // verify the first 13 characters
    //
    if(status_line[0] != 'H'
    || status_line[1] != 'T'
    || status_line[2] != 'T'
    || status_line[3] != 'P'
    || status_line[4] != '/'
    || status_line[5] != '1'        // we only support 1.0 and 1.1
    || status_line[6] != '.'
    || (status_line[7] != '0' && status_line[7] != '1')
    || status_line[8] != ' '
    || status_line[9] < '1' || status_line[9] > '5'
    || status_line[10] < '0' || status_line[10] > '9'
    || status_line[11] < '0' || status_line[11] > '9'
    || status_line[12] != ' ')
    {
        return false;
    }

    // the reason phrase is not valid if it includes control characters
    // other than the horizontal tab; also, I prevent any character
    // above 0x80 because it's considered obsolete; we just cannot work
    // with obsolete servers
    //
    for(std::size_t idx(13); idx < status_line.length(); ++idx)
    {
        char const c(status_line[idx]);
        if((c < ' ' && c != '\t')
        || c >= 0x7F) // we refuse obs-text characters
        {
            return false;
        }
    }

    append_original_header(status_line);

    f_protocol = status_line[7] == '0'
                    ? http_protocol_t::HTTP_PROTOCOL_1_0
                    : http_protocol_t::HTTP_PROTOCOL_1_1;

    f_response_code = (status_line[9] - '0') * 100
                    + (status_line[10] - '0') * 10
                    + (status_line[11] - '0');

    f_reason_phrase = status_line.substr(13);
    if(f_reason_phrase.empty())
    {
        char const * reason_phrase(get_reason_phrase_by_code(f_response_code));
        if(reason_phrase != nullptr)
        {
            f_reason_phrase = reason_phrase;
        }
    }

    return true;
}


/** \brief Parse the specified \p header line.
 *
 * This function parses an HTTP header line and saves the name and value
 * in the response variable member. Note that in modern HTTP we do not
 * support a multi-line header definition. It's not considered legal and
 * all servers are expected not to use that old feature.
 *
 * \code
 *     field-line     = field-name ":" OWS field-value OWS
 *     field-name     = token
 *     field-value    = *field-content
 *     field-content  = field-vchar [ 1*( SP / HTAB / field-vchar ) field-vchar ]
 *     field-vchar    = VCHAR / obs-text
 *     token          = 1*tchar
 *     tchar          = "!" / "#" / "$" / "%" / "&" / "'" / "*"
 *                    / "+" / "-" / "." / "^" / "_" / "`" / "|" / "~"
 *                    / DIGIT / ALPHA
 *     obs-text       = %x80-FF
 *
 *     ALPHA          = %x41-5A / %x61-7A   ; A-Z / a-z
 *     DIGIT          = %x30-39             ; 0-9
 *     HTAB           = %x09                ; horizontal tab
 *     OWS            = *( SP / HTAB )
 *     SP             = %x20                ; space
 *     VCHAR          = %x21-7E             ; visible character
 * \endcode
 *
 * Once the field name and value are extracted, they are added to the
 * response using the add_header(). This may _add_ the header instead
 * (i.e. a list of Set-Cookie). It may append to the value. Or it
 * may replace the value. This is defined in the add_header() function.
 *
 * \warning
 * This function is lenient. If an exception is raised, especially for
 * a double header or cookie definition, it still just returns false
 * instead of letting the exception propagate. However, that means the
 * server sent invalid data and thus it should not be trusted. It is
 * the caller's responsibility to stop at that point.
 *
 * \param[in] header  The header to parse.
 *
 * \return false if the header cannot be parsed safely.
 *
 * \sa append_original_header()
 * \sa add_header()
 */
bool http_response::parse_header(std::string const & header)
{
std::cerr << "--- parse_header(\"" << header << "\");\n";
    std::string::size_type pos(header.find(':'));
    if(pos == 0
    || pos == std::string::npos)
    {
        return false;
    }

    // extract and verify the field name
    //
    std::string const field_name(header.substr(0, pos));
    if(!is_token(field_name))
    {
        return false;
    }

    // skip spaces before the value
    //
    std::string::size_type end(header.length());
    for(++pos; pos < end; ++pos)
    {
        char const c(header[pos]);
        if(c != ' ' && c != '\t')
        {
            break;
        }
    }

    // skip spaces at the end
    //
    for(; end > pos; --end)
    {
        char const c(header[end - 1]);
        if(c != ' ' && c != '\t')
        {
            break;
        }
    }

    // verify that the value are only VCHAR, SP, or HTAB
    //
    if(!is_valid_field_value(header.data() + pos, end - pos))
    {
        return false;
    }

    std::string const field_value(header.substr(pos, end - pos));

    try
    {
        add_header(field_name, field_value);
        append_original_header(header);
    }
    catch(duplicate_header const & e) // some headers cannot be defined twice (i.e. "Content-Length: ...")
    {
        return false;
    }
    catch(duplicate_cookie const & e) // cookies cannot be defined twice; this is based on the name, path, and domain values
    {
        return false;
    }
    catch(invalid_parameter const & e) // cookie name start with an introducer with the wrong casing (i.e. "__SECURE-...")
    {
        return false;
    }

    return true;
}


/** \brief The reason phrase as per the specified code.
 *
 * This function returns the official reason phrase for a specific HTTP code.
 * The servers may return anything they want in the reason phrase field
 * and it may not always be 100% trustworthy. The messages returned by this
 * function, however, will not change and are exactly what a server is
 * expected to return.
 *
 * \param[in] code  The code to convert to a reason string.
 *
 * \return The reason phrase for the specified code or nullptr.
 *
 * \sa get_reason_phrase_by_code_message()
 */
char const * get_reason_phrase_by_code(http_response_code_t code)
{
    switch(code)
    {
    case HTTP_RESPONSE_CODE_CONTINUE:                        return "Continue";
    case HTTP_RESPONSE_CODE_SWITCHING_PROTOCOLS:             return "Switching Protocols";
    case HTTP_RESPONSE_CODE_PROCESSING:                      return "Processing";
    case HTTP_RESPONSE_CODE_EARLY_HINTS:                     return "Early Hints";
    case HTTP_RESPONSE_CODE_UPLOAD_RESUMPTION_SUPPORTED:     return "Upload Resumption Supported";

    case HTTP_RESPONSE_CODE_OK:                              return "OK";
    case HTTP_RESPONSE_CODE_CREATED:                         return "Created";
    case HTTP_RESPONSE_CODE_ACCEPTED:                        return "Accepted";
    case HTTP_RESPONSE_CODE_NON_AUTHORITATIVE_INFO:          return "Non-Authoritative Information";
    case HTTP_RESPONSE_CODE_NO_CONTENT:                      return "No Content";
    case HTTP_RESPONSE_CODE_RESET_CONTENT:                   return "Reset Content";
    case HTTP_RESPONSE_CODE_PARTIAL_CONTENT:                 return "Partial Content";
    case HTTP_RESPONSE_CODE_MULTI_STATUS:                    return "Multi-Status";
    case HTTP_RESPONSE_CODE_ALREADY_REPORTED:                return "Already Reported";
    case HTTP_RESPONSE_CODE_IM_USED:                         return "IM Used";

    case HTTP_RESPONSE_CODE_MULTIPLE_CHOICES:                return "Multiple Choices";
    case HTTP_RESPONSE_CODE_MOVED_PERMANENTLY:               return "Moved Permanently";
    case HTTP_RESPONSE_CODE_FOUND:                           return "Found";
    case HTTP_RESPONSE_CODE_SEE_OTHER:                       return "See Other";
    case HTTP_RESPONSE_CODE_NOT_MODIFIED:                    return "Not Modified";
    case HTTP_RESPONSE_CODE_USE_PROXY:                       return "Use Proxy";
    case HTTP_RESPONSE_CODE_SWITCH_PROXY:                    return "Switch Proxy"; // obsolete
    case HTTP_RESPONSE_CODE_TEMPORARY_REDIRECT:              return "Temporary Redirect";
    case HTTP_RESPONSE_CODE_PERMANENT_REDIRECT:              return "Permanent Redirect";

    case HTTP_RESPONSE_CODE_BAD_REQUEST:                     return "Bad Request";
    case HTTP_RESPONSE_CODE_UNAUTHORIZED:                    return "Unauthorized";
    case HTTP_RESPONSE_CODE_PAYMENT_REQUIRED:                return "Payment Required";
    case HTTP_RESPONSE_CODE_FORBIDDEN:                       return "Forbidden";
    case HTTP_RESPONSE_CODE_NOT_FOUND:                       return "Not Found";
    case HTTP_RESPONSE_CODE_METHOD_NOT_ALLOWED:              return "Method Not Allowed";
    case HTTP_RESPONSE_CODE_NOT_ACCEPTABLE:                  return "Not Acceptable";
    case HTTP_RESPONSE_CODE_PROXY_AUTH_REQUIRED:             return "Proxy Authentication Required";
    case HTTP_RESPONSE_CODE_REQUEST_TIMEOUT:                 return "Request Timeout";
    case HTTP_RESPONSE_CODE_CONFLICT:                        return "Conflict";
    case HTTP_RESPONSE_CODE_GONE:                            return "Gone";
    case HTTP_RESPONSE_CODE_LENGTH_REQUIRED:                 return "Length Required";
    case HTTP_RESPONSE_CODE_PRECONDITION_FAILED:             return "Precondition Failed";
    case HTTP_RESPONSE_CODE_REQUEST_ENTITY_TOO_LARGE:        return "Content Too Large";
    case HTTP_RESPONSE_CODE_REQUEST_URI_TOO_LONG:            return "URI Too Long";
    case HTTP_RESPONSE_CODE_UNSUPPORTED_MEDIA_TYPE:          return "Unsupported Media Type";
    case HTTP_RESPONSE_CODE_REQUESTED_RANGE_NOT_SATISFIABLE: return "Range Not Satisfiable";
    case HTTP_RESPONSE_CODE_EXPECTATION_FAILED:              return "Expectation Failed";
    case HTTP_RESPONSE_CODE_TEAPOT:                          return "I'm a teapot"; // obsolete
    case HTTP_RESPONSE_CODE_MISDIRECTED_REQUEST:             return "Misdirected Request";
    case HTTP_RESPONSE_CODE_UNPROCESSABLE_ENTITY:            return "Unprocessable Content";
    case HTTP_RESPONSE_CODE_LOCKED:                          return "Locked";
    case HTTP_RESPONSE_CODE_FAILED_DEPENDENCY:               return "Failed Dependency";
    case HTTP_RESPONSE_CODE_TOO_EARLY:                       return "Too Early";
    case HTTP_RESPONSE_CODE_UPGRADE_REQUIRED:                return "Upgrade Required";
    case HTTP_RESPONSE_CODE_PRECONDITION_REQUIRED:           return "Precondition Required";
    case HTTP_RESPONSE_CODE_TOO_MANY_REQUESTS:               return "Too Many Requests";
    case HTTP_RESPONSE_CODE_REQUEST_HEADER_FIELDS_TOO_LARGE: return "Request Header Fields Too Large";
    case HTTP_RESPONSE_CODE_UNAVAILABLE_FOR_LEGAL_REASONS:   return "Unavailable For Legal Reasons";

    case HTTP_RESPONSE_CODE_INTERNAL_SERVER_ERROR:           return "Internal Server Error";
    case HTTP_RESPONSE_CODE_NOT_IMPLEMENTED:                 return "Not Implemented";
    case HTTP_RESPONSE_CODE_BAD_GATEWAY:                     return "Bad Gateway";
    case HTTP_RESPONSE_CODE_SERVICE_UNAVAILABLE:             return "Service Unavailable";
    case HTTP_RESPONSE_CODE_GATEWAY_TIMEOUT:                 return "Gateway Timeout";
    case HTTP_RESPONSE_CODE_HTTP_VERSION_NOT_SUPPORTED:      return "HTTP Version Not Supported";
    case HTTP_RESPONSE_CODE_VARIANT_ALSO_NEGOTIATES:         return "Variant Also Negotiates";
    case HTTP_RESPONSE_CODE_INSUFFICIENT_STORAGE:            return "Insufficient Storage";
    case HTTP_RESPONSE_CODE_LOOP_DETECTED:                   return "Loop Detected";
    case HTTP_RESPONSE_CODE_NOT_EXTENDED:                    return "Not Extended "; // obsolete
    case HTTP_RESPONSE_CODE_NETWORK_AUTHENTICATION_REQUIRED: return "Network Authentication Required";
    }

    return nullptr;
}


std::string get_reason_phrase_by_code_message(http_response_code_t code)
{
    char const * reason_phrase(get_reason_phrase_by_code(code));
    if(reason_phrase == nullptr)
    {
        return std::string("Unknown (") + std::to_string(static_cast<int>(code)) + ')';
    }

    return reason_phrase;
}



} // namespace edhttp
// vim: ts=4 sw=4 et
