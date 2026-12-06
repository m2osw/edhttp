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
#include    "edhttp/uri.h"

#include    <edhttp/exception.h>
#include    <edhttp/utils.h>


// snaplogger
//
#include    <snaplogger/message.h>


// snapdev
//
#include    <snapdev/compare_switch_string.h>
#include    <snapdev/hexadecimal_string.h>
#include    <snapdev/join_strings.h>
#include    <snapdev/not_reached.h>
#include    <snapdev/safe_assert.h>
#include    <snapdev/tokenize_string.h>


// libutf8
//
#include    <libutf8/base.h>
#include    <libutf8/libutf8.h>
#include    <libutf8/iterator.h>


// libtld
//
#include    <libtld/tld.h>


// C++
//
#include    <cstring>


// C
//
#include    <netdb.h>


// last include
//
#include    <snapdev/poison.h>




namespace edhttp
{
namespace
{


constexpr std::uint64_t edhttp_encode_char(unsigned char c)
{
    return std::uint64_t(1) << (c & 0x3F);
}

// 00-3F
constexpr std::uint64_t const g_http_url_encode_mask[2] =
{
      edhttp_encode_char('-')
    | edhttp_encode_char('.')
    | edhttp_encode_char('0')
    | edhttp_encode_char('1')
    | edhttp_encode_char('2')
    | edhttp_encode_char('3')
    | edhttp_encode_char('4')
    | edhttp_encode_char('5')
    | edhttp_encode_char('6')
    | edhttp_encode_char('7')
    | edhttp_encode_char('8')
    | edhttp_encode_char('9'),
      edhttp_encode_char('A')
    | edhttp_encode_char('B')
    | edhttp_encode_char('C')
    | edhttp_encode_char('D')
    | edhttp_encode_char('E')
    | edhttp_encode_char('F')
    | edhttp_encode_char('G')
    | edhttp_encode_char('H')
    | edhttp_encode_char('I')
    | edhttp_encode_char('J')
    | edhttp_encode_char('K')
    | edhttp_encode_char('L')
    | edhttp_encode_char('M')
    | edhttp_encode_char('N')
    | edhttp_encode_char('O')
    | edhttp_encode_char('P')
    | edhttp_encode_char('Q')
    | edhttp_encode_char('R')
    | edhttp_encode_char('S')
    | edhttp_encode_char('T')
    | edhttp_encode_char('U')
    | edhttp_encode_char('V')
    | edhttp_encode_char('W')
    | edhttp_encode_char('X')
    | edhttp_encode_char('Y')
    | edhttp_encode_char('Z')
    | edhttp_encode_char('_')
    | edhttp_encode_char('a')
    | edhttp_encode_char('b')
    | edhttp_encode_char('c')
    | edhttp_encode_char('d')
    | edhttp_encode_char('e')
    | edhttp_encode_char('f')
    | edhttp_encode_char('g')
    | edhttp_encode_char('h')
    | edhttp_encode_char('i')
    | edhttp_encode_char('j')
    | edhttp_encode_char('k')
    | edhttp_encode_char('l')
    | edhttp_encode_char('m')
    | edhttp_encode_char('n')
    | edhttp_encode_char('o')
    | edhttp_encode_char('p')
    | edhttp_encode_char('q')
    | edhttp_encode_char('r')
    | edhttp_encode_char('s')
    | edhttp_encode_char('t')
    | edhttp_encode_char('u')
    | edhttp_encode_char('v')
    | edhttp_encode_char('w')
    | edhttp_encode_char('x')
    | edhttp_encode_char('y')
    | edhttp_encode_char('z'),
};



} // no name namespace



/** \brief This function initializes a default URI object.
 *
 * Initialize a default URI object.
 *
 * By default, the scheme is set to HTTP and everything else is set to
 * empty. This also means the original URI is set to empty (and stays that
 * way unless you later call set_uri() with a valid URI.)
 *
 * \sa set_uri()
 * \sa set_scheme()
 * \sa set_username()
 * \sa set_password()
 * \sa set_domain()
 * \sa set_port()
 * \sa set_path()
 * \sa set_option()
 * \sa set_query_string()
 * \sa set_query_option()
 * \sa set_fragment()
 */
uri::uri()
{
}


/** \brief Set the URI to the specified string.
 *
 * This function sets the URI to the specified string. The parsing
 * is the same as in the set_uri() function.
 *
 * \exception invalid_uri
 * This function raises this exception when the input \p u URI is
 * considered invalid.
 *
 * \param[in] u  The URI to assign to this URI object.
 * \param[in] accept_path  Whether to accept path like URIs (such as
 *                         "file:///<path>").
 * \param[in] allow_encoded_slashes  Whether to allow slashes in path segments.
 *
 * \sa set_uri()
 */
uri::uri(
          std::string const & u
        , bool accept_path
        , bool allow_encoded_slashes)
    : f_allow_encoded_slashes(allow_encoded_slashes)
{
    if(!set_uri(u, accept_path))
    {
        throw invalid_uri(
              "URI \""
            + u
            + "\" is considered invalid ("
            + f_last_error_message
            + ").");
    }
}


/** \brief Clean up the URI.
 *
 * The destructor clears the password variable if set.
 *
 * \note
 * This is probably very much useless since many other functions make copies
 * of it and thus the value is likely still available somewhere in the process
 * memory.
 */
uri::~uri()
{
    if(!f_password.empty())
    {
        // clear for safety reasons
        //
        memset(f_password.data(), 0, f_password.length());
    }
}


/** \brief Replace the URI of this object.
 *
 * This function replaces the current object information with the specified
 * \p str data.
 *
 * Before calling this function YOU must force a URI encoding if the
 * URI is not yet encoded.
 *
 * Anything wrong in the syntax and the function returns false. Wrong
 * means empty entries, invalid encoding sequence, a bare IP address
 * when the \p accept_ip is false, etc. The function sets the
 * last error message accordingly.
 *
 * If the function returns false, you can retrieve an error message
 * with the get_last_error_message() function.
 *
 * \code
 * start: scheme "://" authority path query-string fragment
 * \endcode
 *
 * \todo
 * A the moment, the RFC is not followed 100%. We should verify the
 * characters of each element are considered legal for that location.
 * A URI has 5 sections: scheme, authority, path, query string, and
 * fragment. The authority is itself broken up in three parts: userinfo,
 * domain, port. Each one of these sections and sub-sections have a
 * different definition of what is allowed and what isn't. The easiest,
 * I think, will be to retrieve all the sections, then check them,
 * then save everything is all the tests were positive.
 *
 * \sa
 * https://datatracker.ietf.org/doc/html/rfc3986#appendix-A
 *
 * \param[in] str  The new URI to replace all the current data of this object.
 * \param[in] accept_path  Whether to accept path like URIs (such as
 * "file:///<path>").
 * \param[in] accept_ip  Whether a bare IP address is acceptable.
 *
 * \return false if the URI could not be parsed (in which case nothing's
 * changed in the object); true otherwise
 *
 * \sa get_last_error_message()
 */
bool uri::set_uri(
          std::string const & str
        , bool accept_path
        , bool accept_ip)
{
    char const * u(str.c_str());

    // retrieve the scheme
    //
    //     scheme = ALPHA *( ALPHA / DIGIT / "+" / "-" / "." )
    //
    char const * s(u);
    if((*u < 'a' || *u > 'z')
    && (*u < 'A' || *u > 'Z'))
    {
        // an empty string also reaches here
        //
        f_last_error_message = "scheme not starting with an alpha character (a-z or A-Z).";
        return false;
    }
    for(++u;
           (*u >= 'a' && *u <= 'z')
        || (*u >= 'A' && *u <= 'Z')
        || (*u >= '0' && *u <= '9')
        || *u == '+'
        || *u == '-'
        || *u == '.'
        ; ++u);
    if(u[0] != ':')
    {
        f_last_error_message =
                  "found unexpected character '"
                + libutf8::to_visible_ascii(std::string(u, 1))
                + "' in scheme.";
        return false;
    }
    if(u[1] != '/' || u[2] != '/')
    {
        // scheme is not followed by ://
        //
        // (TBD: add support for mailto:...?)
        //
        f_last_error_message = "scheme not followed by \"://\".";
        return false;
    }

    std::string const uri_scheme(s, u - s);
    if(uri_scheme.length() > MAXIMUM_SCHEME_LENGTH)
    {
        f_last_error_message = "scheme name \"" + uri_scheme + "\" is too long.";
        return false;
    }

    // skip the ://
    //
    u += 3;

    std::string username;
    std::string password;
    advgetopt::string_list_t sub_domain_names;
    std::string domain_name;
    std::string tld;
    int port(scheme_to_port(uri_scheme));

    if(*u != '/'
    || !accept_path)
    {
        // retrieve the sub-domains and domain parts
        // we may also discover a name, password, and port
        //
        char const * colon1(nullptr);
        char const * colon2(nullptr);
        char const * at(nullptr);
        for(s = u; *u != '\0' && *u != '/' && *u != '?' && *u != '#'; ++u)
        {
            switch(*u)
            {
            case '[':
                // this should be an IPv6 address, it includes ':' characters
                // so we have to skip it at once
                //
                for(++u; *u != '\0' && *u != ']'; ++u)
                {
                    switch(*u)
                    {
                    case '.':
                    case '0':
                    case '1':
                    case '2':
                    case '3':
                    case '4':
                    case '5':
                    case '6':
                    case '7':
                    case '8':
                    case '9':
                    case ':':
                    case 'A':
                    case 'B':
                    case 'C':
                    case 'D':
                    case 'E':
                    case 'F':
                    case 'a':
                    case 'b':
                    case 'c':
                    case 'd':
                    case 'e':
                    case 'f':
                        break;

                    default:
                        f_last_error_message = "an IPv6 must only include colons and hexadecimal digits.";
                        return false;

                    }
                }
                if(*u != ']')
                {
                    f_last_error_message = "an IPv6 must end with a ']'.";
                    return false;
                }
                break;

            case ':':
                if(colon1 == nullptr)
                {
                    if(at == nullptr)
                    {
                        colon1 = u;
                    }
                    else if(colon2 != nullptr)
                    {
                        f_last_error_message = "more than one ':' in the domain name part (after the '@') [1].";
                        return false;
                    }
                    else
                    {
                        colon2 = u;
                    }
                }
                else
                {
                    if(at != nullptr)
                    {
                        if(colon2 != nullptr)
                        {
                            f_last_error_message = "more than one ':' in the domain name part (after the '@') [2].";
                            return false;
                        }
                        colon2 = u;
                    }
                }
                break;

            case '@':
                if(at != nullptr)
                {
                    // we cannot have more than one @ character that wasn't escaped
                    //
                    f_last_error_message = "more than one '@' character found.";
                    return false;
                }
                at = u;
                break;

            }
        }
        // without an at (@) colon1 indicates a port
        //
        if(at == nullptr && colon1 != nullptr)
        {
            snapdev::SAFE_ASSERT(colon2 == nullptr, "colon2 is not nullptr when at is nullptr?");
            colon2 = colon1;
            colon1 = nullptr;
        }

        std::string full_domain_name;

        // retrieve the data
        //
        if(colon1 != nullptr)
        {
            snapdev::SAFE_ASSERT(at != nullptr, "missing '@' when colon1 is set.");
            username.insert(0, s, colon1 - s);
            s = colon1 + 1;
        }
        if(at != nullptr)
        {
            if(colon1 == nullptr)
            {
                snapdev::SAFE_ASSERT(username.empty(), "found '@' but no colon1 and yet we already have a username defined.");
                username.insert(0, s, at - s);
            }
            else
            {
                password.insert(0, s, at - s);
            }
            s = at + 1;
        }
        if(colon2 != nullptr)
        {
            full_domain_name.insert(0, s, colon2 - s);
            char const * p(colon2 + 1);

            // empty port entries are viewed as "use default port"
            //
            if(p != u)
            {
                port = 0;
                for(; p < u; ++p)
                {
                    char const d(*p);
                    if(d < '0' || d > '9')
                    {
                        // ports only accept digits
                        //
                        f_last_error_message = "port must be a valid decimal number ('";
                        f_last_error_message += std::string(p, u);
                        f_last_error_message += "' was unexpected).";
                        return false;
                    }
                    port = port * 10 + d - '0';
                    if(port > 65535)
                    {
                        // port overflow
                        //
                        f_last_error_message = "port must be between 0 and 65536.";
                        return false;
                    }
                }
            }
        }
        else
        {
            full_domain_name.insert(0, s, u - s);
        }

        // verify that there is a domain name
        //
        if(full_domain_name.empty())
        {
            f_last_error_message = "a domain name is required.";
            return false;
        }

        // force a username if a password is defined
        //
        if(!username.empty())
        {
            username = urldecode(username, 0, &f_last_error_message);
            if(username.empty())
            {
                return false;
            }
        }
        if(!password.empty())
        {
            if(username.empty())
            {
                f_last_error_message = "a username must be defined when a password is specified.";
                return false;
            }
            password = urldecode(password, 0, &f_last_error_message);
            if(password.empty())
            {
                return false;
            }
        }

        // break-up the domain in sub-domains, base domain, and TLD
        //
        if(full_domain_name[0] != '[')
        {
            full_domain_name = urldecode(full_domain_name, 0, &f_last_error_message);
            if(full_domain_name.empty())
            {
                return false;
            }
        }
        if(!process_domain(full_domain_name, sub_domain_names, domain_name, tld))
        {
            if(!accept_ip)
            {
                f_last_error_message =
                      "could not verify domain name \""
                    + full_domain_name
                    + "\".";
                return false;
            }

            // prevent lookup (we want to verify that it is an IP)
            //
            addr::addr_parser p;
            p.set_allow(addr::allow_t::ALLOW_REQUIRED_ADDRESS, true);
            p.set_allow(addr::allow_t::ALLOW_ADDRESS_LOOKUP, false);
            p.set_allow(addr::allow_t::ALLOW_PORT, false);
            p.set_protocol(IPPROTO_TCP); // TODO: better manage this issue...
            addr::addr_range::vector_t result(p.parse(full_domain_name));
            if(result.size() != 1)
            {
                f_last_error_message =
                      "could not parse \""
                    + full_domain_name
                    + "\" as a domain name or an IP address.";
                return false;
            }
            if(result[0].has_to()
            || result[0].is_range()
            || !result[0].has_from())
            {
                // TBD: after all, a domain name could represent a set of
                //      IPs to try to connect to so a range here could be
                //      supported as well
                //
                //      but at the moment the syntax prevents any ranges
                //
                f_last_error_message =                                                      // LCOV_EXCL_LINE
                      "it looks like \""                                                    // LCOV_EXCL_LINE
                    + full_domain_name                                                      // LCOV_EXCL_LINE
                    + "\" is a range of IP addresses, which is not supported in a URI.";    // LCOV_EXCL_LINE
                return false;                                                               // LCOV_EXCL_LINE
            }
            domain_name = result[0].get_from().to_ipv4or6_string(addr::STRING_IP_BRACKET_ADDRESS);
        }
    }

    // now we are ready to parse further (i.e. path)
    //
    advgetopt::string_list_t uri_path;
    if(*u != '\0')
    {
        // skip the '/' if present
        //
        if(*u == '/')
        {
            ++u;
        }
        for(s = u; *u != '\0' && *u != '?' && *u != '#'; ++u)
        {
            if(*u == '/')
            {
                if(s != u)
                {
                    // decode one segment
                    //
                    std::string const segment(urldecode(std::string(s, u - s), 0, &f_last_error_message));
                    if(segment.empty())
                    {
                        return false;
                    }
                    if(segment != ".")
                    {
                        if(!f_allow_encoded_slashes
                        && segment.find('/') != std::string::npos)
                        {
                            f_last_error_message =
                                  "path segment \""
                                + segment
                                + "\" includes a slash.";
                            return false;
                        }
                        uri_path.push_back(segment);
                    }
                }

                // skip the '/'
                //
                s = u + 1;
            }
        }
        if(s != u)
        {
            // last segment when it does not end with '/'
            //
            std::string const segment(urldecode(std::string(s, u - s), 0, &f_last_error_message));
            if(segment.empty())
            {
                return false;
            }
            if(segment != ".")
            {
                if(!f_allow_encoded_slashes
                && segment.find('/') != std::string::npos)
                {
                    f_last_error_message =
                          "path segment \""
                        + segment
                        + "\" includes a slash.";
                    return false;
                }
                uri_path.push_back(segment);
            }
        }
    }

    uri_options_t query_strings;
    if(*u == '?')
    {
        // skip the '?' and then any (invalid?) introductory '&'
        //
        do
        {
            ++u;
        }
        while(*u == '&');
        char const * e(nullptr);
        for(s = u;; ++u)
        {
            if(*u == '\0' || *u == '&' || *u == '#')
            {
                if(e == nullptr)
                {
                    // special case when a parameter appears without value
                    // ...&name&...
                    //
                    e = u;
                }
                std::string name(s, e - s);
                if(name.empty())
                {
                    // this is a very special case!!!
                    // ...&=value&...
                    // so we use a "special" name, also even that name could be
                    // defined in the query string (with '%2A=value')
                    //
                    name = "*";
                }
                else
                {
                    name = urldecode(name, 0, &f_last_error_message);
                    if(name.empty())
                    {
                        return false;
                    }
                }

                // query strings are saved as options (name/value pairs)
                // although the value may not be defined at all (...&name&...)
                // query string names are case sensitive (as per 6.2.2.1 of RFC 3986)
                //
                std::string value;
                if(e != u)
                {
                    // note that we reach here if there is an equal sign,
                    // the value may still be empty (i.e. u - e - 1 == 0 is
                    // possible)
                    //
                    value = std::string(e + 1, u - e - 1);
                }
                if(query_strings.find(name) != query_strings.end())
                {
                    // two parameters with the same name, refused
                    //
                    // (this is not correct as far as URIs are concerned,
                    // the same parameter can appear any number of times,
                    // but in our world, we consider that useless and
                    // possibly dangerous)
                    //
                    f_last_error_message =
                          "query string \""
                        + name
                        + "\" found more than once.";
                    return false;
                }
                if(value.empty())
                {
                    query_strings[name] = std::string();
                }
                else
                {
                    query_strings[name] = urldecode(value, DECODE_FLAG_RELAX, &f_last_error_message);
                    if(query_strings[name].empty())
                    {
                        return false; // LCOV_EXCL_LINE
                    }
                }

                // skip all the & and then reset s and e
                //
                while(*u == '&')
                {
                    ++u;
                }
                if(*u == '\0' || *u == '#')
                {
                    // reached the end of the query strings
                    //
                    break;
                }
                s = u;
                e = nullptr;
            }
            if(e == nullptr && *u == '=')
            {
                e = u;
            }
        }
    }

    // finally check for a fragment
    //
    // NOTE: browsers do not send servers the fragment data,however, 
    //       URIs defined on the server side can very well include such.
    //
    std::string uri_fragment;
    if(*u == '#')
    {
        ++u;
        if(*u != '\0')
        {
            uri_fragment = urldecode(u, DECODE_FLAG_RELAX, &f_last_error_message);
            if(uri_fragment.empty())
            {
                return false; // LCOV_EXCL_LINE
            }
        }
    }

    // the path may include some ".." which we want to eliminate
    // note that contrary to Unix we do not accept "/.." as an equivalent
    // to "/" and we do not verify that all the paths exist... (i.e.
    // if "c" does not exist under "/a/b" (path /a/b/c), then it should
    // be an error to use "/a/b/c/.." since "/a/b/c" cannot be computed.)
    //
    if(!clean_path(uri_path))
    {
        return false;
    }

    // totally unchanged URI, but only if it is considered valid
    //
    f_original = str;

    // now decode all the entries that may be encoded
    //
    f_scheme = uri_scheme;
    f_username = username;
    f_password = password;
    if(port != -1)
    {
        f_port = port;
    }
    f_domain = domain_name;
    f_top_level_domain = tld;
    f_sub_domains = sub_domain_names;
    f_path = uri_path;

    // options come from parsing the sub-domains, query strings and paths
    // and at this point we do not have that information...
    //
    f_options.clear();
    f_addresses.clear();

    f_query_strings = query_strings;
    f_fragment = uri_fragment;

    return true;
}


/** \brief Clean a set of path segments from ".." entries.
 *
 * This function goes through the list of segments, if it finds a "..",
 * it gets removed along with the previous segment.
 *
 * If the first segment is "..", i.e. there is no previous segment to
 * remove, then the function returns false. In that case, the path is
 * considered invalid.
 *
 * \param[in] path_segments  The vector of path segments to tweak.
 *
 * \return true if the cleaning worked as expected; false if the
 * function finds a ".." as the first segment, which means the path
 * is invalid.
 */
bool uri::clean_path(advgetopt::string_list_t & path_segments)
{
    int max_path(path_segments.size());
    for(int i(0); i < max_path; ++i)
    {
        if(path_segments[i] == ".")
        {
            // remove the "." -- at the moment the only caller does not
            // add those thus they do not get removed here
            //
            path_segments.erase(path_segments.begin() + i, path_segments.begin() + i + 1);  // LCOV_EXCL_LINE
            --i;                                                                            // LCOV_EXCL_LINE
            max_path -= 1;                                                                  // LCOV_EXCL_LINE
        }
        else if(path_segments[i] == "..")
        {
            if(i == 0 || max_path < 2)
            {
                // the path starts with a ".." or has too many ".."
                //
                f_last_error_message = "found \"..\" at the beginning of your path.";
                return false;
            }

            // remove the ".." and previous path segment
            //
            path_segments.erase(path_segments.begin() + i - 1, path_segments.begin() + i + 1);
            i -= 2;
            max_path -= 2;
        }
    }

    return true;
}


/** \brief Return the original URI used to define the URI object.
 *
 * This function returns the original URI as defined when calling the
 * set_uri() or creating the URI object with the uri() constructor
 * accepting a string.
 *
 * Note that it is possible to use the uri object without using the
 * set_uri() or a string in the constructor by calling the setters of
 * the different parts of a URI. This is actually how snap_child was doing
 * it because Apache does not give us one plain URI, instead we get pre
 * separated parts. Therefore the get_original_uri() is always empty when
 * called from that f_uri variable.
 *
 * Note that this URI may still include security issues, although if the
 * input was not considered valid (i.e. did not have a valid scheme, etc.)
 * then this function also returns an empty string.
 *
 * \return A constant reference to the original URI.
 */
std::string const & uri::get_original_uri() const
{
    return f_original;
}


/** \brief Return the current URI define in this URI object.
 *
 * This function concatenate all the URI parts in a fully qualified URI
 * and returns the result.
 *
 * This function does NOT take the rules in account (since it does not
 * know anything about them.) So you may want to consider using the
 * uri_rules::process_uri() function instead.
 *
 * \note
 * The returned URI is already encoded as required by HTTP and such.
 *
 * \param[in] redact  If this string is not empty and the URI includes a
 * password, this string is used instead of the password. This is often set
 * to something like "XXX" or similar.
 *
 * \return The URI represented by this URI object.
 */
std::string uri::get_uri(std::string const & redact) const
{
    std::string result(f_scheme);

    result += "://";

    // username/password if defined
    //
    if(!f_username.empty())
    {
        result += urlencode(f_username);
        if(!f_password.empty())
        {
            result += ':';
            result += urlencode(redact.empty() ? f_password : redact);
        }
        result += '@';
    }

    // full domain
    //
    // domains should rarely require encoding for special characters, however,
    // it often is for international domains that make use of UTF-8 characters
    // outside of the standard ASCII letters and those definitively require
    // URL encoding to work right.
    //
    result += urlencode(full_domain());
    if(f_port != scheme_to_port(f_scheme))
    {
        result += ':';
        result += std::to_string(f_port);
    }
    result += '/';

    // path if any
    //
    std::string const p(path());
    if(!p.empty())
    {
        snapdev::SAFE_ASSERT(p[0] != '/');
        result += p;
    }

    // query string
    //
    std::string const q(query_string());
    if(!q.empty())
    {
        result += '?';
        result += q;
    }

    // fragment
    //
    if(!f_fragment.empty())
    {
        result += '#';
        result += urlencode(f_fragment, "!/~="); // TODO: nearly all characters are allowed in fragments
    }

    return result;
}


/** \brief Retrieve the URI of the website.
 *
 * This function returns the URI of the website, without any path,
 * query string options, fragment. The port is included only if it
 * does not correspond to the scheme and the \p include_port flag
 * is set to true.
 *
 * \note
 * The \p include_port parameter does not force the inclusion of the
 * port if the port is the default for the specified scheme. So if the
 * port is 80 and the scheme is http, it will never be included.
 * Similarly, if the port is 443 and the scheme https, then it does not
 * get included.
 *
 * \param[in] include_port  Whether the port should be included.
 * \param[in] include_user  Whether the username and password are included.
 *
 * \return The domain name with the scheme and optionally the port and user info.
 */
std::string uri::get_website_uri(bool include_port, bool include_user) const
{
    std::string result(f_scheme);

    result += "://";

    if(include_user
    && !f_username.empty())
    {
        result += urlencode(f_username);
        if(!f_password.empty())
        {
            result += ':';
            result += urlencode(f_password);
        }
        result += '@';
    }

    result += full_domain();

    // only include the port if the caller wants it and if it does not
    // match the default scheme port
    //
    if(include_port
    && scheme_to_port(f_scheme) != f_port)
    {
        result += ':';
        result += std::to_string(f_port);
    }

    result += '/';

    return result;
} // LCOV_EXCL_LINE


/** \brief Return the last error message.
 *
 * This function returns the last error message from the set_uri() call.
 *
 * \todo
 * Make other functions also generate errors.
 *
 * \return The last error message or an empty string.
 */
std::string uri::get_last_error_message() const
{
    return f_last_error_message;
}


/** \brief Clear the last error message.
 *
 * This function makes sure that the last error message is cleared so
 * new errors can be detected by checking whether the last error message
 * is an empty string or not.
 */
void uri::clear_last_error_message()
{
    f_last_error_message.clear();
}


/** \brief Retrieve a part by name.
 *
 * This function allows you to retrieve a part by name.
 *
 * The supported parts are:
 *
 * \li domain -- The domain name
 * \li fragment -- The fragment
 * \li full-domain -- The full domain: with sub-domains, domain, and TLD
 * \li is-unix -- whether the address represents a Unix or Internet socket
 * \li option -- The option number \p part
 * \li option-count -- The number of options
 * \li original -- The original URI or ""
 * \li password -- The password
 * \li path -- The segment number \p part
 * \li path-count -- the number of paths
 * \li port -- the port number
 * \li query-string -- The query string number \p part
 * \li query-string-count -- The number of query strings
 * \li scheme -- The scheme
 * \li sub-domain -- The sub-domain name number \p part
 * \li sub-domain-count -- The number of sub-domains
 * \li tld or top-level-domain -- the top-level domain name
 * \li uri -- the full URI as you want it in an href="..." attribute
 * \li username -- The username
 *
 * \param[in] name  The named part to retrieve.
 * \param[in] part  The part number when required (i.e. sub-domains)
 *
 * \return The data representing this part as a string.
 */
std::string uri::get_part(std::string const & name, int part) const
{
    if(name.empty())
    {
        // should this be an error?
        return "";
    }
    switch(name[0])
    {
    case 'D':
    case 'd':
        if(snapdev::compare_upper_exact_switch_string<"DOMAIN">(name))
        {
            return f_domain;
        }
        break;

    case 'F':
    case 'f':
        if(snapdev::compare_upper_exact_switch_string<"FRAGMENT">(name))
        {
            return f_fragment;
        }
        if(snapdev::compare_upper_exact_switch_string<"FULL-DOMAIN">(name))
        {
            return full_domain();
        }
        break;

    case 'I':
    case 'i':
        if(snapdev::compare_upper_exact_switch_string<"IS-PORT-SECURE">(name))
        {
            return is_port_secure() ? "secure" : "insecure";
        }
        if(snapdev::compare_upper_exact_switch_string<"IS-SCHEME-SECURE">(name))
        {
            return is_scheme_secure() ? "secure" : "insecure";
        }
        if(snapdev::compare_upper_exact_switch_string<"IS-UNIX">(name))
        {
            return is_unix() ? "unix" : "inet";
        }
        break;

    case 'O':
    case 'o':
        if(snapdev::compare_upper_exact_switch_string<"OPTION">(name))
        {
            if(static_cast<std::size_t>(part) >= f_options.size())
            {
                throw out_of_range(
                      "no option "
                    + std::to_string(part)
                    + " available (valid inclusive range 0 to "
                    + std::to_string(f_options.size() - 1)
                    + ").");
            }
            auto it(f_options.begin());
            std::advance(it, part);
            return it->second;
        }
        if(snapdev::compare_upper_exact_switch_string<"OPTION-COUNT">(name))
        {
            return std::to_string(f_options.size());
        }
        if(snapdev::compare_upper_exact_switch_string<"ORIGINAL">(name))
        {
            return f_original;
        }
        break;

    case 'P':
    case 'p':
        if(snapdev::compare_upper_exact_switch_string<"PASSWORD">(name))
        {
            return f_password;
        }
        if(snapdev::compare_upper_exact_switch_string<"PATH">(name))
        {
            if(static_cast<std::size_t>(part) >= f_path.size())
            {
                throw out_of_range(
                      "no path segment "
                    + std::to_string(part)
                    + " available (valid inclusive range 0 to "
                    + std::to_string(f_path.size() - 1)
                    + ").");
            }
            return f_path[part];
        }
        if(snapdev::compare_upper_exact_switch_string<"PATH-COUNT">(name))
        {
            return std::to_string(f_path.size());
        }
        if(snapdev::compare_upper_exact_switch_string<"PORT">(name))
        {
            return std::to_string(f_port);
        }
        break;

    case 'Q':
    case 'q':
        if(snapdev::compare_upper_exact_switch_string<"QUERY-STRING">(name))
        {
            if(static_cast<std::size_t>(part) >= f_query_strings.size())
            {
                throw out_of_range(
                      "no query-string "
                    + std::to_string(part)
                    + " available (valid inclusive range 0 to "
                    + std::to_string(f_query_strings.size() - 1)
                    + ").");
            }
            auto it(f_query_strings.begin());
            std::advance(it, part);
            return it->second;
        }
        if(snapdev::compare_upper_exact_switch_string<"QUERY-STRING-COUNT">(name))
        {
            return std::to_string(f_query_strings.size());
        }
        break;

    case 'R':
    case 'r':
        if(snapdev::compare_upper_exact_switch_string<"REDACTED-URI">(name))
        {
            return get_uri("***");
        }
        break;

    case 'S':
    case 's':
        if(snapdev::compare_upper_exact_switch_string<"SCHEME">(name))
        {
            return f_scheme;
        }
        if(snapdev::compare_upper_exact_switch_string<"SUB-DOMAIN">(name))
        {
            if(static_cast<std::size_t>(part) >= f_sub_domains.size())
            {
                throw out_of_range(
                      "no sub-domain "
                    + std::to_string(part)
                    + " available (valid inclusive range 0 to "
                    + std::to_string(f_sub_domains.size() - 1)
                    + ").");
            }
            return f_sub_domains[part];
        }
        if(snapdev::compare_upper_exact_switch_string<"SUB-DOMAIN-COUNT">(name))
        {
            return std::to_string(f_sub_domains.size());
        }
        break;

    case 'T':
    case 't':
        if(snapdev::compare_upper_exact_switch_string<"TLD">(name)
        || snapdev::compare_upper_exact_switch_string<"TOP-LEVEL-DOMAIN">(name))
        {
            return f_top_level_domain;
        }
        break;

    case 'U':
    case 'u':
        if(snapdev::compare_upper_exact_switch_string<"URI">(name))
        {
            return get_uri();
        }
        if(snapdev::compare_upper_exact_switch_string<"USERNAME">(name))
        {
            return f_username;
        }
        break;

    case 'W':
    case 'w':
        if(snapdev::compare_upper_exact_switch_string<"WEBSITE-URI">(name))
        {
            return get_website_uri(false, false);
        }
        break;

    default:
        // no match for other characters
        break;

    }

    return std::string();
}


/** \brief Set a user name.
 *
 * This function changes the URI user name definition. In many cases,
 * using a username in your URI is not considered safe.
 *
 * You may pass an empty string to remove the user name.
 *
 * \param[in] username  The new user name of the URI.
 */
void uri::set_username(std::string const & username)
{
    f_username = username;
}


/** \brief Get the user name.
 *
 * This function returns the URI user name. In most cases, a URI should not
 * have a user name and password so this function is likely to return an
 * empty string.
 *
 * In most cases, when you define a user name you also define a password.
 * Note, however, that without a user name, the password is ignored and
 * not output to a URI (like by the get_uri() function). This does not
 * prevent the URI from holding a copy of your password.
 *
 * \return The URI user name.
 *
 * \sa get_password()
 */
std::string const & uri::get_username() const
{
    return f_username;
}


/** \brief Get the URI password.
 *
 * A URI can include a password. This function allows you to replace that
 * password with another.
 *
 * \note
 * The password is not encrypted while kept in meomry.
 *
 * \param[in] password  The URI new password.
 */
void uri::set_password(std::string const & password)
{
    f_password = password;
}


/** \brief Get the URI password.
 *
 * Ths URI can include a password. This function retrieves that password.
 *
 * \remark
 * A password is not output by the get_uri() function when there is not
 * user name. The formatting of the URI is invalid with only a password.
 *
 * \note
 * The password is not encrypted while kept in meomry.
 *
 * \return The password of the URI or an empty string.
 *
 * \sa get_username()
 */
std::string const & uri::get_password() const
{
    return f_password;
}


/** \brief Change the scheme.
 *
 * This function is called to set the scheme.
 *
 * The name of the scheme is not checked since this can be used
 * for any URI, not just the HTTP and HTTPS schemes. However, the
 * function verifies that the name is valid, which means it has
 * to start with a letter, be 64 characters or less, and only
 * include letters, digits, and the '+', '-', and '.' characters.
 *
 * \param[in] uri_scheme  The name of the scheme.
 */
void uri::set_scheme(std::string const & uri_scheme)
{
    if(uri_scheme.empty())
    {
        throw invalid_parameter("the uri_scheme parameter cannot be an empty string.");
    }
    if(uri_scheme.length() > MAXIMUM_SCHEME_LENGTH)
    {
        throw invalid_parameter(
              "the uri_scheme parameter cannot be more than "
            + std::to_string(MAXIMUM_SCHEME_LENGTH)
            + " characters.");
    }
    char const * u(uri_scheme.c_str());
    if((*u < 'a' || *u > 'z')
    && (*u < 'A' || *u > 'Z'))
    {
        throw invalid_parameter("the uri_scheme parameter must start with a letter (a-z or A-Z).");
    }
    for(++u;
           (*u >= 'a' && *u <= 'z')
        || (*u >= 'A' && *u <= 'Z')
        || (*u >= '0' && *u <= '9')
        || *u == '+'
        || *u == '-'
        || *u == '.'
        ; ++u);
    if(*u != '\0')
    {
        throw invalid_parameter("the uri_scheme parameter must only include letter (a-z or A-Z), digits (0-9), and '+', '-', or '.' characters.");
    }

    f_scheme = uri_scheme;
}


/** \brief Retrieve a copy of the scheme.
 *
 * This value is the name that defines how messages are being
 * sent between the client and the server.
 *
 * The main interface only accepts "http" and "https", but the
 * uri object accepts all schemes so one can write URIs
 * with schemes such as "ftp", "mail", and "gopher".
 *
 * \return A constant reference to the scheme of this URI.
 */
std::string const & uri::scheme() const
{
    return f_scheme;
}


/** \brief Check whether the scheme implies a secure connection.
 *
 * The name of the scheme is checked to determine whether it is considered
 * secure or not. For example, HTTPS returns true, whereas, HTTP returns
 * false.
 *
 * The default is to return false, so most schemes are considered unsecure
 * by default which may not be the case in real life.
 *
 * \note
 * The port may also be checked with is_port_secure(). Note that if you
 * set the port to 443 but the scheme to HTTP, then one function returns
 * true and the other false.
 *
 * \return true if the named scheme is considered secure.
 *
 * \sa is_port_secure()
 */
bool uri::is_scheme_secure() const
{
    return edhttp::is_scheme_secure(f_scheme);
}


/** \brief Process a domain name and break it up.
 *
 * This function processes a domain name and breaks it up in
 * the domain name, the sub-domains, and the TLD.
 *
 * \note
 * If the function returns false, then the out parameters may not
 * all be defined properly. None of them should be used in that
 * case anyway.
 *
 * \param[in] full_domain_name  The complete domain with sub-domains and TLD.
 * \param[out] sub_domain_names  An array of sub-domains, may be empty.
 * \param[out] domain_name  The domain by itself (no TLD and no sub-domain.)
 * \param[out] tld  The TLD part by itself.
 *
 * \return true if the function succeeds, false otherwise
 */
bool uri::process_domain(
      std::string const & full_domain_name
    , advgetopt::string_list_t & sub_domain_names
    , std::string & domain_name
    , std::string & tld)
{
    // first check whether this is an allowed local domain name such as
    // "localhost" or a machine on the LAN; in that case, we do not define
    // a TLD or sub-domain names
    //
    char const * fd(full_domain_name.c_str());
    if(is_accepted_domain(full_domain_name))
    {
        sub_domain_names.clear();
        domain_name = full_domain_name;
        tld.clear();
        return true;
    }

    // otherwise lets determine the TLD using the tld()
    // function from the libtld library

    // (note that the URI is expected to be encoded so the UTF-8
    // encoding is the same as ASCII)
    //
    tld_info info;
    tld_result r(::tld(fd, &info));
    if(r != TLD_RESULT_SUCCESS)
    {
        // (should we accept TLD_RESULT_INVALID URIs?)
        // the URI doesn't end with a known TLD
        //
        return false;
    }

    // got the TLD, save it in the user's supplied variable
    //
    tld = urldecode(info.f_tld);

    // search where the domain name starts
    //
    char const *compute_domain_name(fd + info.f_offset);
    while(compute_domain_name > fd)
    {
        --compute_domain_name;
        if(*compute_domain_name == '.')
        {
            ++compute_domain_name;
            break;
        }
    }
    domain_name = urldecode(std::string(compute_domain_name, info.f_tld - compute_domain_name));

    // now cut the remainder on each period, these are the sub-domains
    // there may be none if there are no other periods in the full name
    //
    if(compute_domain_name > fd)
    {
        // forget the period
        //
        --compute_domain_name;
    }
    std::string all_sub_domains(std::string(fd, compute_domain_name - fd));

    // verify that all the sub-domains are valid (i.e. no "..")
    //
    if(!all_sub_domains.empty())
    {
        snapdev::tokenize_string(sub_domain_names, all_sub_domains, ".");

        for(auto & sub_domain : sub_domain_names)
        {
            if(sub_domain.empty())
            {
                // sub-domains cannot be empty or the URI includes
                // two period one after the other (this should actually
                // be caught by the tld() call.)
                //
                return false; // LCOV_EXCL_LINE
            }

            // make sure it is decodable
            //
            sub_domain = urldecode(sub_domain);

            // TODO: look into whether we have to check for periods in the
            //       decoded sub-domain names (i.e. a %2E is probably not a
            //       valid character in a sub-domain name, at the same time
            //       if we reach here, there should not be such a DNS entry...
            //       but not automatically because a hacker can take an IP
            //       and use it with any URI and send an HTTP request that
            //       way... still, we would catch that in our domain/website
            //       canonicalization.) Maybe we should decode the domain part
            //       first, then parse it.
        }
    }

    return true;
}


/** \brief Set the domain to 'domain'.
 *
 * This function changes the URI to the specified full domain.
 * This means changing the set of sub-domains, the TLD and the domain
 * it-self are updated with the corresponding data from the full domain.
 * The function takes care of breaking the input
 *
 * If any error is discovered in the full domain name, then the internal
 * variables do not get modified.
 *
 * Note that the domain is not expected to include a user name, password
 * and port information. You want to get rid of that information before
 * calling this function or consider calling set_uri() instead.
 *
 * \note
 * The only potential problem is when you get an out of memory error
 * while allocating a string.
 *
 * \todo
 * Check that the URL is not an IPv4 or IPv6 address. Such will always
 * fail and we should look into avoiding the use of an exception in
 * that circumstance.
 *
 * \exception uri_exception_invalid_uri
 * If the domain cannot properly be broken up in sub-domains,
 * the doman name and the tld, then this exception is raised.
 *
 * \param[in] full_domain_name  A full domain name, without scheme, path,
 *                              query string or fragment.
 */
void uri::set_domain(std::string const & full_domain_name)
{
    advgetopt::string_list_t sub_domain_names;
    std::string domain_name;
    std::string tld;
    if(!process_domain(full_domain_name, sub_domain_names, domain_name, tld))
    {
        throw invalid_uri(
              "could not break up \""
            + full_domain_name
            + "\" as a valid domain name.");
    }

    f_domain = domain_name;
    f_top_level_domain = tld;
    f_sub_domains = sub_domain_names;

    f_addresses.clear();
}


/** \brief Reconstruct the full domain from the broken down information
 *
 * This function rebuilds a full domain name from the broken down
 * data saved in the URI: the sub-domains, the domain name,
 * and the TLD.
 *
 * \todo
 * Add caching so calling the function more than once will be fast.
 *
 * \return The full domain name representation of this URI.
 */
std::string uri::full_domain() const
{
    std::string full_domains(snapdev::join_strings(f_sub_domains, "."));
    if(!full_domains.empty())
    {
        full_domains += '.';
    }
    full_domains += f_domain;
    full_domains += f_top_level_domain;
    return full_domains;
} // LCOV_EXCL_LINE


/** \brief Get the top level domain name.
 *
 * This function returns the top level domain name by itself.
 * For example, in "www.example.com", the top level domain name
 * is "com".
 *
 * \return The top level domain name of the URI.
 */
std::string const & uri::top_level_domain() const
{
    return f_top_level_domain;
}


/** \brief Get the domain name by itself.
 *
 * This function returns the stripped down domain name. This name
 * has no period since it includes no sub-domains and no top level
 * domain names.
 *
 * \return The stripped down domain name.
 */
std::string const & uri::domain() const
{
    return f_domain;
}


/** \brief Return the concatenated list of sub-domains.
 *
 * This function returns the concatenated list of sub-domains
 * in one string.
 *
 * \return The concatenated sub-domains separated by periods.
 */
std::string uri::sub_domains() const
{
    return snapdev::join_strings(f_sub_domains, ".");
}


/** \brief Return the number of sub-domains defined.
 *
 * This function defines a set of sub-domains.
 *
 * \return The number of sub-domains.
 */
int uri::sub_domain_count() const
{
    return f_sub_domains.size();
}


/** \brief Return one of the sub-domain names.
 *
 * This function returns the specified domain name.
 *
 * \param[in] part  The sub-domain name index.
 *
 * \return The sub-domain corresponding to the specified index.
 */
std::string uri::sub_domain(int part) const
{
    if(static_cast<std::size_t>(part) >= f_sub_domains.size())
    {
        throw out_of_range(
              "no sub-domain "
            + std::to_string(part)
            + " available (valid inclusive range 0 to "
            + std::to_string(f_sub_domains.size() - 1)
            + ").");
    }
    return f_sub_domains[part];
}


/** \brief Return the array of sub-domains.
 *
 * This function gives you a constant reference to all the sub-domains
 * at once. You may use this function to make use of the list iterator,
 * for example.
 *
 * The strings are in order as in the first is the left-most sub-domain
 * (or the furthest away from the domain name.)
 *
 * \return A list of strings representing the sub-domains.
 */
advgetopt::string_list_t const & uri::sub_domains_list() const
{
    return f_sub_domains;
}


/** \brief Transforms the hostname and port in an array of addresses.
 *
 * This function generates an array of addresses for the specified
 * hostname and port.
 *
 * The function calls the full_domain() function to get the domain name
 * and uses get_port() for the port. From the resulting data, it attempts
 * to compute one or more addresses which can be used to connect to
 * the specified domain (i.e. if you have an IPv6 and IPv4 or multiple
 * computers, then this will return more than one IP address).
 *
 * The domain can later be retrieved using the addr::get_hostname()
 * function.
 *
 * \warning
 * The returned reference is lost if the URI is modified with a call to
 * set_uri() or similar. Make a copy if the URI may be modified before
 * you are done with the vector of addresses.
 *
 * \note
 * At the moment, the addresses are given a hard coded TTL of 5 min.
 * It is expected that the Ubuntu system we use has an address resolver
 * caching IPs for as long as the corresponding DNS says it can be cached
 * for. So in effect our TTL just ensures fast retrieval for 5 min.
 * which should be more than sufficient in most cases.
 *
 * \param[in] order  The set of flags used by the libaddr parser to sort
 * the results. By default, we sort the addresses with an IPv6 first,
 * then an IPv4, the next IPv6, etc. removing empty entries. This is
 * useful when implementing a Happy Eyeballs algorithm since the IPs will
 * be in the correct order in the returned vector.
 *
 * \return A reference to a vector of addr::addr objects.
 */
addr::addr::vector_t const & uri::addresses(addr::sort_t order) const
{
    // invalidate the addresses if too old
    //
    if(f_valid_addresses < snapdev::now())
    {
        f_addresses.clear();
    }
    if(f_addresses.empty())
    {
        addr::addr_parser p;
        p.set_default_port(get_port());
        p.set_protocol(IPPROTO_TCP);
        p.set_sort_order(order);
        p.set_allow(addr::allow_t::ALLOW_REQUIRED_ADDRESS, true);
        addr::addr_range::vector_t const ranges(p.parse(full_domain()));
        f_addresses = addr::to_addresses(ranges);
        f_valid_addresses = snapdev::now() + snapdev::timespec_ex(5 * 60.0); // time out in 5 min.
    }

    return f_addresses;
}


/** \brief Set the port to the specified string.
 *
 * This function changes the port of the URI from what it is now
 * to the specified value.
 *
 * The port value must be a positive number or zero.
 *
 * Negative values or other invalid numbers generate an error.
 *
 * You can retrieve the port number with the get_port() function.
 *
 * \exception invalid_parameter
 * This function raises this exception if an invalid port is detected
 * (negative, larger than 65535, or characters other than 0-9).
 *
 * \param[in] port  The new port for this URI object.
 */
void uri::set_port(std::string const & port)
{
    long const p(std::stol(port));
    if(p < 0 || p > 65535)
    {
        throw invalid_parameter(
              "\""
            + port
            + "\" is an invalid port number.");
    }
    f_port = p;
    f_addresses.clear();
}


/** \brief Set the port to the specified string.
 *
 * This function changes the port of the URI from what it is now
 * to the specified value.
 *
 * The port value must be a positive number or zero.
 *
 * Negative values or invalid numbers generate an error.
 *
 * \exception invalid_parameter
 * This function raises this exception if an invalid port is
 * detected (negative or characters other than 0-9).
 *
 * \param[in] port  The new port for this URI object.
 */
void uri::set_port(int port)
{
    if(port < 0 || port > 65535)
    {
        throw invalid_parameter(
              "port \""
            + std::to_string(port)
            + "\" is out of range (0 to 65535).");
    }
    f_port = port;
    f_addresses.clear();
}


/** \brief Retrieve the port number.
 *
 * This function returns the specific port used to access
 * the server. This parameter can be used as one of the
 * options used to select a specific website.
 *
 * \return The port as an integer.
 */
int uri::get_port() const
{
    return f_port;
}


/** \brief Retrieve the port number as a string.
 *
 * This function returns the specific port used to access
 * the server as a string instead of an integer.
 *
 * \return The port as a string.
 */
std::string uri::get_str_port() const
{
    return std::to_string(f_port);
}


/** \brief Check whether the port is considered secure.
 *
 * This function checks the network port and determine whether it is
 * considered secure. For example, port 443 is considered secure when
 * port 80 is not.
 *
 * \note
 * The is_scheme_secure() can also be called to check the scheme. Since
 * the port and scheme may not be \em connected, the results of both
 * functions can be different.
 *
 * \return true if the URI port is considered to be used for secure connections.
 */
bool uri::is_port_secure() const
{
    return edhttp::is_port_secure(f_port);
}


/** \brief Check whether the URI represents a Unix path.
 *
 * The set_uri() function sets the domain to an empty string if the URI
 * represents a Unix URI (i.e. a path to a file representing a socket).
 *
 * Note that the function does not in any way verify whether the other
 * parameters than f_domain are valid and represent a correct Unix
 * URI. This is the responsibility of the caller.
 *
 * \return true if the domain string is empty.
 */
bool uri::is_unix() const
{
    return f_domain.empty();
}


/** \brief Define whether encoded slashes are allowed in segments.
 *
 * By default, a segment cannot include a `%2F` character. This prevents
 * various types of directory traversal attacks. If you are using a
 * URI against a system such as a database, you may want to allow slashes
 * within segments. Then set this field to true before calling the
 * set_uri() function.
 *
 * \note
 * The set_path() does not allow you to define a segment with an embedded
 * slash character, so you can receive such but not easily generate them
 * with this interface.
 *
 * \param[in] allow  Whether to allow encoded slashes (`%2F`) in path
 *                   segments.
 */
void uri::set_allow_encoded_slashes(bool allow)
{
    f_allow_encoded_slashes = allow;
}


bool uri::get_allow_encoded_slashes() const
{
    return f_allow_encoded_slashes;
}


/** \brief Replace the current path.
 *
 * This function can be used to replace the entire path of
 * the URI by starting the new path with a slash (/something).
 * If the \p path parameter does not start with a slash, then
 * it is used as a relative path from the existing path.
 *
 * A path includes parts separated by one or more slashes (/).
 * The function removes parts that are just "." since these
 * mean "this directory" and they would not be valid in a
 * canonicalized path.
 *
 * A path may include one or more ".." as a path part. These
 * mean remove one part prior.
 *
 * The ".." are accepted in any path, however, it must be
 * correct in that it is not possible to use ".." without at
 * least one part just before that (i.e. "/this/one/../other/one" is
 * valid, but "/../that/one/is/not" since ".." from / does not
 * exist. This is not how Unix usually manages paths since
 * in Unix / and /.. are one and the same directory.)
 *
 * Note that if you wanted to make use of the hash bang feature,
 * you would still make use of this function to setup your path in
 * the URI object. The hash bang feature determines how
 * the path is handled when you get the URI with get_uri().
 *
 * \exception uri_exception_invalid_path
 * The function raises this exception if the path includes more
 * ".." than there are "normal" parts on the left side of the "..".
 *
 * \param[in] uri_path  The path for this URI.
 *
 * \sa path()
 */
void uri::set_path(std::string uri_path)
{
    // check whether the path starts with a '/':
    // if so, then we replace the existing path;
    // if not, then we append uri_path to the existing path.
    //
    if((uri_path.empty() || uri_path[0] != '/')
    && !f_path.empty())
    {
        uri_path = snapdev::join_strings(f_path, "/") + '/' + uri_path;
    }

    // if the path starts with a '/' or includes a double '/'
    // within itself, it will be removed
    //
    advgetopt::string_list_t p;
    snapdev::tokenize_string(p, uri_path, {"/"}, true);

    // next we remove all "." and ".." (and the previous part); if ".." was
    // at the start of the path, then an exception is raised
    //
    int max_parts(p.size());
    for(int i(0); i < max_parts; ++i)
    {
        if(p[i] == ".")
        {
            // canonicalization includes removing "." parts which are
            // viewed exactly as empty parts
            //
            p.erase(p.begin() + i);
            --i;
            --max_parts;
        }
        else if(p[i] == "..")
        {
            // note: max should not be less than 2 if i != 0
            //
            if(i == 0 || max_parts < 2)
            {
                throw invalid_path(
                      "path \""
                    + uri_path
                    + "\" is not valid (it includes too many \"..\").");
            }
            p.erase(p.begin() + i - 1, p.begin() + i + 1);
            i -= 2;
            max_parts -= 2;
        }
    }

    // the input was valid, save the new result
    //
    f_path.swap(p);
}


/** \brief Return the full path.
 *
 * This function returns the full concatenated path of the URI.
 *
 * By default the function encodes the path appropriately. The path can
 * thus be used anywhere an encoded path is accepted. The encoding can be
 * avoided by setting the \p encoded flag to false.
 *
 * Note that a non encoded path may include / characters instead of
 * the %2F encoded character and thus not match the internal path.
 *
 * \note
 * The URL encode will not encode the ~ character which is at times
 * used for user references (~username/...).
 *
 * \warning
 * The result of the function returns what looks like a relative path.
 * This is useful since in many cases you need to remove the starting
 * slash, so we avoid adding it in the first place. If there is no path,
 * the function returns the empty string ("").
 *
 * \param[in] encoded  Defines whether the resulting path should be URL encoded.
 * By default the path is URL encoded as expected by the HTTP scheme.
 *
 * \return The complete path of the URI without a starting "/".
 */
std::string uri::path(bool encoded) const
{
    if(encoded)
    {
        // try to reserve space to avoid realloc() as much as possible
        // the 100 is for encoded characters and we otherwise assume an
        // average of 32 bytes per segment, including the '/' separator
        //
        std::string output;
        output.reserve(100 + f_path.size() * 32);

        bool first(true);
        for(auto const & segment : f_path)
        {
            if(first)
            {
                first = false;
            }
            else
            {
                output += '/';
            }
            output += urlencode(segment, "~");
        }
        return output;
    }
    return snapdev::join_strings(f_path, "/");
}


/** \brief Retrieve the number of segments defined in the path.
 *
 * This function returns the number of segments defined in the
 * path. Each name can be retrieved with the path_segment() function.
 *
 * The function may return 0 if no segment names are defined.
 *
 * \return The number of segments available.
 *
 * \sa path_segment()
 */
int uri::path_count() const
{
    return f_path.size();
}


/** \brief Get a segment from the path.
 *
 * This function is used to retrieve a specific segment in the path.
 * This is useful when you make use of a segment as a dynamic
 * name. For example with a path such as "journal/george",
 * path_segment(1); returns "george" which may be the name of
 * the journal owner.
 *
 * When you use this function to retrieve dynamic entries, it is
 * assumed that you do it after the path options were removed so a
 * path such as "en/journal/george" would be changed to
 * "journal/george" and path_segment(1); would still return
 * "george".
 *
 * \exception out_of_range
 * This function raises this exception if the \p part parameter is
 * outside the range of segments available. \p part should be
 * between 0 and path_count() - 1. If the path is empty, then this
 * function cannot be called.
 *
 * \param[in] part  The index of the segment to retrieve.
 *
 * \return The segment.
 *
 * \sa path_count();
 */
std::string uri::path_segment(int part) const
{
    if(static_cast<std::size_t>(part) >= f_path.size())
    {
        throw out_of_range(
              "no path segment "
            + std::to_string(part)
            + " available (valid inclusive range 0 to "
            + std::to_string(f_path.size() - 1)
            + ").");
    }
    return f_path[part];
}


/** \brief The array of segments.
 *
 * This function returns a reference to the array used to hold the
 * segments forming the URI path.
 *
 * \warning
 * Make sure to copy the result if you are going to modify the path
 * before you're done with it.
 *
 * \return A constant reference to the list of strings forming the path.
 */
advgetopt::string_list_t const & uri::path_list() const
{
    return f_path;
}


/** \brief Set an option.
 *
 * This function is used to define the value of an option in a URI.
 * Remember that options only work internally. They do not make it
 * to the URI itself.
 *
 * Setting the value to an empty string has the effect of deleting
 * the given option. You may also call the unset_option() function.
 *
 * \param[in] name  The name of the option to set.
 * \param[in] value  The new value for this option.
 *
 * \sa option()
 * \sa unset_option()
 */
void uri::set_option(std::string const& name, std::string const& value)
{
    if(value.empty())
    {
        auto it(f_options.find(name));
        if(it != f_options.end())
        {
            f_options.erase(it);
        }
    }
    else
    {
        f_options[name] = value;
    }
}

/** \brief Remove the specified option.
 *
 * This function is used to remove (delete) an option from the list
 * of options. For example, going to a page where the language is
 * neutral, you probably want to remove the language option.
 *
 * \param[in] name  The name of the option to remove.
 *
 * \sa set_option();
 */
void uri::unset_option(std::string const & name)
{
    auto it(f_options.find(name));
    if(it != f_options.end())
    {
        f_options.erase(it);
    }
}


/** \brief Retrieve the value of the named option.
 *
 * This function retrieves the current value of the named option.
 *
 * If the option is not defined, then the function returns an empty
 * string. The empty string always represents an undefined option.
 *
 * \param[in] name  The name of the option to retrieve.
 *
 * \return The value of the named option.
 *
 * \sa set_option();
 */
std::string uri::option(std::string const& name) const
{
    auto it(f_options.find(name));
    if(it != f_options.end())
    {
        return it->second;
    }
    return std::string();
}


/** \brief Retrieve the number of currently defined options.
 *
 * This function returns the number of options that can be retrieved
 * with the option() function using an index. If the function returns
 * zero, then no options are defined.
 *
 * \return The number of options defined in this URI.
 */
int uri::option_count() const
{
    return f_options.size();
}


/** \brief Retrieve an option by index.
 *
 * This function allows you to retrieve the name and value of an option
 * using its index. The index (\p part) must be a number between 0 and
 * option_count() - 1.
 *
 * \param[in] part  The index of the option to retrieve.
 * \param[out] name  The name of the option being retrieved.
 *
 * \return The value of the option being retrieved.
 *
 * \sa option();
 * \sa option_count();
 */
std::string uri::option(int part, std::string & name) const
{
    if(static_cast<std::size_t>(part) >= f_options.size())
    {
        throw out_of_range(
              "no option "
            + std::to_string(part)
            + " available (valid inclusive range 0 to "
            + std::to_string(f_options.size() - 1)
            + ").");
    }
    auto it(f_options.begin());
    std::advance(it, part);
    name = it->first;
    return it->second;
}


/** \brief Retrieve the map of options.
 *
 * This function returns the map of options so one can use the begin()
 * and end() functions to go through the entire list without having to
 * use the option() function.
 *
 * \return A constant reference to the map of options.
 *
 * \sa option();
 */
uri::uri_options_t const& uri::options_list() const
{
    return f_options;
}


/** \brief Set a query string option.
 *
 * This function is used to change the named query string with the
 * specified value.
 *
 * \warning
 * If the name is the empty string, then nothing happens.
 *
 * \param[in] name  The name of the query string option.
 * \param[in] value  The value of the query string option.
 *
 * \sa unset_query_option()
 */
void uri::set_query_option(std::string const & name, std::string const & value)
{
    if(!name.empty())
    {
        f_query_strings[name] = value;
    }
}


/** \brief Add a value to a query string option.
 *
 * This function is used to add the specified value to the named query string.
 * We support adding values by adding a comma in between each value. The
 * code does not currently verify whether the values themselves already
 * include a comma.
 *
 * \param[in] name  The name of the query string option.
 * \param[in] value  The value to be appended.
 *
 * \sa set_query_option()
 * \sa unset_query_option()
 */
void uri::add_query_option(std::string const & name, std::string const & value)
{
    if(!name.empty())
    {
        if(!f_query_strings[name].empty())
        {
            f_query_strings[name] += ',';
        }
        f_query_strings[name] += value;
    }
}


/** \brief Unset the named query string option.
 *
 * This function ensures that the named query string option is deleted
 * and thus will not appear in the URI.
 *
 * \param[in] name  The name of the option to delete.
 *
 * \sa set_query_option()
 */
void uri::unset_query_option(std::string const & name)
{
    if(!name.empty())
    {
        auto it(f_query_strings.find(name));
        if(it != f_query_strings.end())
        {
            f_query_strings.erase(it);
        }
    }
}


/** \brief Set the query string.
 *
 * This function is used to reset the query string to the
 * parameters defined in this URI query string.
 *
 * The function does not clear all the existing query strings,
 * it only replaces existing entries. This also means that
 * it does not detect whether the input includes the same option
 * more than once and only the last one sticks.
 *
 * The query string variable names and data gets URL decoded.
 *
 * \warning
 * This function does not clear the existing list of query
 * string options.
 *
 * \param[in] uri_query_string  The query string to add to the existing data.
 *
 * \sa clear_query_options()
 */
void uri::set_query_string(std::string const & uri_query_string)
{
    advgetopt::string_list_t value_pairs;
    snapdev::tokenize_string(value_pairs, uri_query_string, {"&"}, true);
    for(auto const & name_value : value_pairs)
    {
        std::string::size_type const pos(name_value.find('='));
        if(pos == std::string::npos)
        {
            // no value
            //
            f_query_strings[urldecode(name_value)] = std::string();
        }
        else if(pos == 0)
        {
            // name is missing, use "*" instead
            //
            f_query_strings["*"] = urldecode(name_value.substr(1));
        }
        else
        {
            f_query_strings[urldecode(name_value.substr(0, pos))] = urldecode(name_value.substr(pos + 1));
        }
    }
}


/** \brief Clear all query option strings.
 *
 * This is useful if you want to "start fresh" with the base URI.
 */
void uri::clear_query_options()
{
    f_query_strings.clear();
}


/** \brief Generate the query string.
 *
 * This function goes through the list of defined query string options
 * and builds the resulting query string to generate the final URI.
 *
 * The result is URL encoded since you would otherwise not know
 * where/which equal and ampersand are legal.
 *
 * \return The URI query string.
 */
std::string uri::query_string() const
{
    std::string result;
    for(auto const & name_value : f_query_strings)
    {
        if(!result.empty())
        {
            result += '&';
        }
        result += urlencode(name_value.first);

        // add the value only if not empty
        //
        if(!name_value.second.empty())
        {
            // we now support commas in URIs because... well... it is
            // common and it won't break anything
            //
            result += '=';
            result += urlencode(name_value.second, ",");
        }
    }
    return result;
} // LCOV_EXCL_LINE


/** \brief Retrieve whether a query option is defined.
 *
 * This function returns true if a query option is defined. Note that
 * an option may be the empty string ("") and that cannot be distinguish
 * from the empty string ("") returned when the query_option() function
 * is used against an undefined option.
 *
 * \param[in] name  The name of the option to query.
 *
 * \return true when the has_query_option() is defined.
 *
 * \sa query_option();
 */
bool uri::has_query_option(std::string const & name) const
{
    if(!name.empty())
    {
        return f_query_strings.find(name) != f_query_strings.end();
    }

    return false;
}

/** \brief Retrieve a query string option.
 *
 * This function is used to retrieve the current value of a query
 * string option.
 *
 * Note that you cannot know whether an option is defined using this
 * function since the function returns an empty string whether it is
 * empty or undefined. Instead, use the has_query_option() function
 * to determine whether an option is defined.
 *
 * \param[in] name  Name of the query string option to return.
 *
 * \sa has_query_option();
 */
std::string uri::query_option(std::string const & name) const
{
    if(!name.empty())
    {
        auto const it(f_query_strings.find(name));
        if(it != f_query_strings.end())
        {
            return it->second;
        }
    }

    return std::string();
}

/** \brief Return the number of options are defined in the query string.
 *
 * This function returns the number of options currently defined in the
 * query string. This is useful to go over the list of options with the
 * query_option(int part, QString& name) function.
 *
 * \return The number of query string options currently defined.
 */
int uri::query_option_count() const
{
    return f_query_strings.size();
}

/** \brief Retrieve an option specifying its index.
 *
 * This function returns the name and value of the option defined at
 * index \p part.
 *
 * The index must be between 0 and the number of options available minus
 * 1 (i.e. query_options_count() - 1).
 *
 * \param[in] part  The index of the query string option to retrieve.
 * \param[out] name  The name of the option at that index.
 *
 * \return The value of the option at that index.
 *
 * \sa query_option_count();
 */
std::string uri::query_option(int part, std::string & name) const
{
    if(static_cast<std::size_t>(part) >= f_query_strings.size())
    {
        throw out_of_range(
              "no query-option "
            + std::to_string(part)
            + " available (valid inclusive range 0 to "
            + std::to_string(f_query_strings.size() - 1)
            + ").");
    }
    auto it(f_query_strings.begin());
    std::advance(it, part);
    name = it->first;
    return it->second;
}

/** \brief Return the complete map of query strings.
 *
 * This function returns a reference to the internal map of query strings.
 * This is useful to use the begin()/end() and other functions to go through
 * the whole list of parameters.
 *
 * \return A constant reference to the internal query string map.
 */
uri::uri_options_t const & uri::query_string_list() const
{
    return f_query_strings;
}


/** \brief Define the fragment for this URI.
 *
 * This function is used to setup the fragment used in this URI. Any valid
 * character is allowed. Anything over 0x80 must be valid UTF-8.
 *
 * Any character is allowed in fragments. However, most need to be encoded.
 * When you set the fragment, the characters are not expected to be encoded
 * yet.
 *
 * \param[in] uri_fragment  The new value for the fragment.
 *
 * \sa fragment()
 */
void uri::set_fragment(std::string const & uri_fragment)
{
    for(libutf8::utf8_iterator it(uri_fragment); it != uri_fragment.end(); ++it)
    {
        char32_t const c(*it);
        if(c == libutf8::NOT_A_CHARACTER
        || c < ' '
        || c == 0x7F
        || (c >= 0x80 && c <= 0xAF))
        {
            throw invalid_parameter(
                  "fragment strings cannot include a control character.");
        }
    }
    f_fragment = uri_fragment;
}


/** \brief Retrieve the current fragment.
 *
 * This function returns a copy of the current fragment. The empty string
 * represents the fact that the fragment is not defined.
 *
 * \return A constant reference to the fragment.
 */
std::string const & uri::fragment() const
{
    return f_fragment;
}


/** \brief Compare two URIs against each other.
 *
 * This function compares two URIs and returns true if they are
 * equal. The URIs are tested using what the get_uri() function
 * generates which means not 100% of the information included
 * in the URI object.
 *
 * \param[in] rhs  The right handside to compare this against.
 *
 * \return true when both URIs are equal.
 */
bool uri::operator == (const uri& rhs) const
{
    return get_uri() == rhs.get_uri();
}


/** \brief Compare two URIs against each other.
 *
 * This function compares two URIs and returns true if they are
 * not equal. The URIs are tested using what the get_uri() function
 * generates which means not 100% of the information included
 * in the URI object.
 *
 * \param[in] rhs  The right handside to compare this against.
 *
 * \return true when both URIs differ.
 */
bool uri::operator != (uri const & rhs) const
{
    return !operator == (rhs);
}


/** \brief Compare two URIs against each other.
 *
 * This function compares two URIs and returns true if this is
 * smaller than the \p rhs parameter. The URIs are tested using
 * what the get_uri() function generates which means not 100% of
 * the information included in the URI object.
 *
 * \param[in] rhs  The right handside to compare this against.
 *
 * \return true when this is smaller than rhs.
 */
bool uri::operator < (uri const & rhs) const
{
    return get_uri() < rhs.get_uri();
}


/** \brief Compare two URIs against each other.
 *
 * This function compares two URIs and returns true if this is
 * smaller or equal to \p rhs. The URIs are tested using
 * what the get_uri() function generates which means not 100% of
 * the information included in the URI object.
 *
 * \param[in] rhs  The right handside to compare this against.
 *
 * \return true when this is smaller or equal to rhs.
 */
bool uri::operator <= (uri const & rhs) const
{
    return get_uri() <= rhs.get_uri();
}


/** \brief Compare two URIs against each other.
 *
 * This function compares two URIs and returns true if this is
 * larger than the \p rhs parameter. The URIs are tested using
 * what the get_uri() function generates which means not 100% of
 * the information included in the URI object.
 *
 * \param[in] rhs  The right handside to compare this against.
 *
 * \return true when this is larger than rhs.
 */
bool uri::operator > (uri const & rhs) const
{
    return !operator <= (rhs);
}


/** \brief Compare two URIs against each other.
 *
 * This function compares two URIs and returns true if this is
 * larger or equal to \p rhs. The URIs are tested using
 * what the get_uri() function generates which means not 100% of
 * the information included in the URI object.
 *
 * \param[in] rhs  The right handside to compare this against.
 *
 * \return true when this is larger or equal to rhs.
 */
bool uri::operator >= (uri const & rhs) const
{
    return !operator < (rhs);
}


/** \brief Encode a URI so it is valid for HTTP.
 *
 * This function encodes all the characters that need to be encoded
 * for a URI to be valid for the HTTP scheme.
 *
 * WARNING: This encodes the entire string. Remember that the string
 * cannot include characters such as :, /, @, ?, =, &, #, ~ which at
 * times appear in fully qualified URIs. Instead, it must be built
 * piece by piece.
 *
 * Note that we do not encode underscores.
 *
 * The \p accepted parameter can be used to avoid converting certain
 * characters (such as / in an fragment and ~ in a path).
 *
 * \param[in] in  URI to encode.
 * \param[in] accepted  Extra characters accepted and not encoded. This
 * parameter cannot be set to nullptr. Use "" instead if no extra characters
 * are accepted.
 *
 * \return The encoded URI, it may be equal to the input.
 */
std::string urlencode(std::string const & in, char const * accepted)
{
    std::string encoded;
    encoded.reserve(in.length() + (in.size() >> 2) + 8);

    std::uint64_t mask[2] = {
        [0] = g_http_url_encode_mask[0],
        [1] = g_http_url_encode_mask[1],
    };
    //std::uint64_t low(g_http_url_encode_low);
    //std::uint64_t high(g_http_url_encode_high);

    if(accepted != nullptr)
    {
        for(char const * a(accepted); *a != '\0'; ++a)
        {
            unsigned char c(*a);
            if(c >= 0x80)
            {
                throw unknown_encoding(
                      "character 0x"
                    + snapdev::int_to_hex(*a, true, 2)
                    + " cannot be kept unencoded.");
            }
            mask[c >> 6] |= edhttp_encode_char(c);
        }
    }

    for(auto const u : in)
    {
        unsigned char c(u);
        if(c < 0x80 && (mask[c >> 6] & edhttp_encode_char(c)) != 0)
        {
            encoded += u;
        }
        else
        {
            // note that we are encoding spaces as %20 and not +
            // because the + should not be supported anymore
            //
            char const hex[3] = {
                '%',
                snapdev::g_hex_upper_digits[c >> 4],
                snapdev::g_hex_upper_digits[c & 0x0F],
            };
            encoded.append(hex, sizeof(hex));
        }
    }

    return encoded;
} // LCOV_EXCL_LINE


/** \brief Decode the %XX characters of a string.
 *
 * This function decodes all the %XX characters that can be decoded.
 * This to different URI components as required while parsing happens.
 * The uri object only returns decoded data and you on set decoded
 * data. The set_uri() and get_uri() functions, however, expect
 * those encoded. So the function is available but when you deal
 * with a uri object, you should never have to call it.
 *
 * The input is not checked except for '%' characters. If such are
 * invalid, then the function returns an empty string and generates
 * an error string in \p errmsg.
 *
 * For a `%` character to be valid, the next two bytes must represent
 * hexadecimal characters and the resulting code must not be a control
 * or over 0x7F. It is possible to accept such with the
 * DECODE_FLAG_ALLOW_BINARY for controls (include '\0') and
 * DECODE_FLAG_ALLOW_UTF8 for values of 0x7F.
 *
 * Also, if the DECODE_FLAG_PLUS_TO_SPACE flag is set, then the "+"
 * character is also transformed in a space. This is for the
 * `application/x-www-form-urlencoded` format. In other location,
 * it is fully deprecated.
 *
 * \param[in] in  The URI to encode.
 * \param[in] flags  A set of DECODE_FLAG_...
 * \param[out] errmsg  If not null, string where error message is returned.
 *
 * \return The decoded URI, it may be equal to the input. If an empty string
 * is returned, then an error occurred and the input is considered invalid.
 * In that case, an error message is saved in \p errmsg if not nullptr.
 */
std::string urldecode(std::string const & in, decode_flag_t flags, std::string * errmsg)
{
    std::string out;

    int c(0);
    for(std::size_t idx(0); idx < in.size(); ++idx)
    {
        switch(in[idx])
        {
        case '+':
            if((flags & DECODE_FLAG_PLUS_TO_SPACE) != 0)
            {
                out += ' ';
            }
            else
            {
                out += '+';
            }
            break;

        case '%':
            c = -1;
            if(idx + 2 < in.size())
            {
                c = snapdev::hexdigit_to_number(in[idx + 1], false);
                if(c != -1)
                {
                    int const d(snapdev::hexdigit_to_number(in[idx + 2], false));
                    if(d != -1)
                    {
                        c = c * 16 + d;
                    }
                    else
                    {
                        c = -1;
                    }
                }
            }
            if(c == -1)
            {
                if((flags & DECODE_FLAG_RELAX) == 0)
                {
//#ifdef DEBUG
//SNAP_LOG_TRACE() << "url decode?! [" << uri << "]";
//#endif
                    if(errmsg != nullptr)
                    {
                        *errmsg = "urldecode(\""
                                + libutf8::to_visible_ascii(in)
                                + "\", 0x"
                                + snapdev::int_to_hex(flags, true, 4)
                                + ", ...) failed because of an invalid %XX character (digits are "
                                + (idx + 1 >= in.size() ? std::string("?") : std::to_string(in[idx + 1]))
                                + " / "
                                + (idx + 2 >= in.size() ? std::string("?") : std::to_string(in[idx + 2]))
                                + ").";
                    }
                    return std::string();
                }
                // keep the % as is
                //
                out += '%';
                continue;
            }

            if(((flags & DECODE_FLAG_ALLOW_BINARY) == 0 && (c < ' ' || c == 0x7F) && c != '\t')
            || ((flags & DECODE_FLAG_ALLOW_UTF8) == 0 && c >= 0x80))
            {
                if(errmsg != nullptr)
                {
                    *errmsg = "urldecode(\""
                            + libutf8::to_visible_ascii(in)
                            + "\", 0x"
                            + snapdev::int_to_hex(flags, true, 4)
                            + ", ...) failed because a %"
                            + in[idx + 1]
                            + in[idx + 2]
                            + " character represents an invalid character.";
                }
                return std::string();
            }

            // skip the percent and the first hexadecimal character, the
            // second hexadecimal character is skipped in the for() statement
            //
            idx += 2;
            out += static_cast<char>(c);
            break;

        default:
            out += in[idx];
            break;

        }
    }

    return out;
}


/** \brief Return the port corresponding to a scheme.
 *
 * This function determines what port corresponds to a given scheme
 * assuming that the default is being used.
 *
 * It will handle common schemes internally, others make use of the
 * /etc/services file via the services function calls.
 *
 * \todo
 * Move this code to the libaddr library (addr::set_port() is doing the
 * same work and the TODO.md has more details) and there make use of
 * advgetopt to read files from a .d folder.
 *
 * \param[in] scheme  The scheme to convert to a port number.
 *
 * \return The corresponding port number or -1 if the function cannot
 *         determine that number.
 */
int scheme_to_port(std::string const & scheme)
{
    if(scheme == g_name_edhttp_scheme_http) // 99% so put it first
    {
        return 80;
    }
    if(scheme == g_name_edhttp_scheme_https) // 0.9% so put it next
    {
        return 443;
    }
    if(scheme == g_name_edhttp_scheme_ftp)
    {
        return 21;
    }
    if(scheme == g_name_edhttp_scheme_ssh)
    {
        return 22;
    }
    if(scheme == g_name_edhttp_scheme_telnet)
    {
        return 23;
    }
    if(scheme == g_name_edhttp_scheme_smtp)
    {
        return 25;
    }
    if(scheme == g_name_edhttp_scheme_gopher)
    {
        return 70;
    }

    // not a common service, ask the system... (probably less than 0.01%)
    //
    char buf[1024];
    struct servent service = {};
    struct servent * list(nullptr);
    int r(getservbyname_r(scheme.c_str(), g_name_edhttp_scheme_tcp, &service, buf, sizeof(buf), &list));
    if(r != 0 || list == nullptr)
    {
        r = getservbyname_r(scheme.c_str(), g_name_edhttp_scheme_udp, &service, buf, sizeof(buf), &list);
        if(r != 0 || list == nullptr)
        {
            // we don't know...
            //
            return -1;
        }
    }
    return ntohs(service.s_port);
}


bool is_scheme_secure(std::string const & uri_scheme)
{
    if(!uri_scheme.empty())
    {
        switch(uri_scheme[0])
        {
        case 'a':
        case 'A':
            return snapdev::compare_upper_exact_switch_string<"AMQPS">(uri_scheme);

        case 'd':
        case 'D':
            return snapdev::compare_upper_exact_switch_string<"DOMAIN-S">(uri_scheme);

        case 'f':
        case 'F':
            return snapdev::compare_upper_exact_switch_string<"FTPS">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"FTPS-DATA">(uri_scheme);

        case 'h':
        case 'H':
            return snapdev::compare_upper_exact_switch_string<"HTTPS">(uri_scheme);

        case 'i':
        case 'I':
            return snapdev::compare_upper_exact_switch_string<"IMAPS">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"IRCS-U">(uri_scheme);

        case 'l':
        case 'L':
            return snapdev::compare_upper_exact_switch_string<"LDAPS">(uri_scheme);

        case 'n':
        case 'N':
            return snapdev::compare_upper_exact_switch_string<"NNTPS">(uri_scheme);

        case 'p':
        case 'P':
            return snapdev::compare_upper_exact_switch_string<"POP3S">(uri_scheme);

        case 'r':
        case 'R':
            return snapdev::compare_upper_exact_switch_string<"RSYNC">(uri_scheme);

        case 's':
        case 'S':
            return snapdev::compare_upper_exact_switch_string<"SMTPS">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"SNNTP">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"SSH">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"SSMTP">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"SUBMISSIONS">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"SUUCP">(uri_scheme)
                || snapdev::compare_upper_exact_switch_string<"SYSLOG-TLS">(uri_scheme);

        case 't':
        case 'T':
            return snapdev::compare_upper_exact_switch_string<"TELNETS">(uri_scheme);

        case 'u':
        case 'U':
            return snapdev::compare_upper_exact_switch_string<"URD">(uri_scheme);

        case 'w':
        case 'W':
            return snapdev::compare_upper_exact_switch_string<"WSS">(uri_scheme);

        }
    }

    return false;
}


bool is_port_secure(int port)
{
    switch(port)
    {
    case 22:    // ssh
    case 443:   // https
    case 465:   // submissions ssmtp smtps urd
    case 563:   // nntps snntp
    case 636:   // ldaps
    case 853:   // domain-s
    case 873:   // rsync
    case 989:   // ftps-data
    case 990:   // ftps
    case 992:   // telnets
    case 993:   // imaps
    case 995:   // pop3s
    case 4031:  // suucp
    case 5671:  // amqps
    case 6514:  // syslog-tls
    case 6697:  // ircs-u
        return true;

    default:
        return false;

    }
    snapdev::NOT_REACHED();
}



} // namespace edhttp
// vim: ts=4 sw=4 et
