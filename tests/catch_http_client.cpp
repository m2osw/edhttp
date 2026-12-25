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
 * \brief Verify the http_client_connection and related classes.
 *
 * This file implements tests to verify that the HTTP class used to
 * connect to an HTTP server is working as expected.
 *
 * The test creates a separate server so the client can connect to
 * something.
 */

// edhttp
//
#include    <edhttp/http_client_connection.h>

#include    <edhttp/http_cache.h>
#include    <edhttp/exception.h>


// self
//
#include    "catch_main.h"


// eventdispatcher
//
#include    <eventdispatcher/communicator.h>
#include    <eventdispatcher/tcp_server_client_connection.h>
#include    <eventdispatcher/tcp_server_connection.h>


// libutf8
//
#include    <libutf8/libutf8.h>


// snapdev
//
#include    <snapdev/hexadecimal_string.h>
#include    <snapdev/tokenize_string.h>


// snaplogger
//
#include    <snaplogger/message.h>


// C
//
#include    <string.h>



namespace
{



void tweak_case(std::string & s)
{
    for(auto & c : s)
    {
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))
        && rand() % 100 > 80)
        {
            c ^= 0x20;
        }
    }
}


class client_connection;

// assuming the ed::communicator does it's work properly, we do not need
// to create a thread to have a server; it's a bit weaker as a test because
// that means things are not happening 100% in parallel, but it should
// simplify the test for now
//
class server_connection
    : public ed::tcp_server_connection
{
public:
                        server_connection(addr::addr const & a);
    virtual             ~server_connection() override;

    virtual void        process_accept() override;

private:
    std::shared_ptr<client_connection>  f_client = std::shared_ptr<client_connection>();
};


// this is the client connection server side
//
class client_connection
    : public ed::tcp_server_client_connection
{
public:
    typedef std::shared_ptr<client_connection>      pointer_t;

                        client_connection(server_connection * parent, ed::tcp_bio_client::pointer_t client);
                        client_connection(client_connection const & rhs) = delete;
    virtual             ~client_connection() override = default;

    client_connection   operator = (client_connection const & rhs) = delete;

    virtual void        process_read() override;

private:
    server_connection * f_parent = nullptr;
};


class expected_response_info
{
public:
    typedef std::shared_ptr<expected_response_info>     pointer_t;

    void                verify(http::http_request::pointer_t request);

    void                set_expected_protocol(edhttp::http_protocol_t protocol);
    void                set_expected_response_code(int response_code);
    void                set_expected_response_phrase(std::string const & response_phrase);
    void                set_expected_body(std::string const & body);
    void                add_expected_header(std::string const & name, std::string const & value);
    void                add_expected_cookie(edhttp::http_cookie::pointer_t cookie);

private:
    typedef std::map<std::string, std::string>      expected_header_t;

    edhttp::http_protocol_t         f_expected_protocol = edhttp::http_protocol_t::HTTP_PROTOCOL_UNKNOWN;
    int                             f_expected_response_code = -1;
    std::optional<std::string>      f_expected_response_phrase = std::optional<std::string>();
    std::string                     f_expected_body = std::string();
    expected_header_t               f_expected_headers = expected_header_t();
    edhttp::http_cookie::vector_t   f_expected_cookies = edhttp::http_cookie::vector_t();
};


void expected_response_info::verify(http::http_request::pointer_t request)
{
    CATCH_REQUIRE(response->get_request() == request);

    // TODO: test the date properly... (we need to pass it so the server can send a specific date)
    //
    //CATCH_REQUIRE(response->get_original_header() == 
    //        "HTTP/1.1 200 OK\r\n"
    //        "content-length:88\r\n"
    //        "date:???\r\n"
    //        "\r\n");

    CATCH_REQUIRE(f_expected_protocol == response->get_protocol());
    CATCH_REQUIRE(f_expected_response_code == response->get_response_code());
    if(f_expected_response_phrase.has_value())
    {
        CATCH_REQUIRE(f_expected_response_phrase.value() == response->get_reason_phrase());
    }
    else
    {
        CATCH_REQUIRE(edhttp::get_reason_phrase_by_code(f_expected_response_code) == response->get_reason_phrase());
    }

    edhttp::buffer_t const & body(response->get_response());
    std::string const s(reinterpret_cast<char const *>(body.data()), body.size());
    CATCH_REQUIRE(f_expected_body == s);
    CATCH_REQUIRE(f_expected_body == response->get_response_as_string());

    for(auto const & h : f_expected_headers)
    {
        CATCH_REQUIRE(response->has_header(tweak_case(h.f_name)));
        CATCH_REQUIRE(h.f_value == response->get_header(tweak_case(h.f_name)));
    }

    // TODO: we may want to support a way to support multiple cookies with
    //       the same name although these tests are probably complicated
    //       enough as is; multiple names are already verified in the
    //       catch_http_cookie.cpp tests
    //
    edhttp::http_cookie::vector_t const & response_cookies(response->get_cookies());
    if(f_expected_cookies.empty())
    {
        CATCH_REQUIRE(response_cookies.empty());
    }
    else
    {
        for(auto const & c : f_expected_cookies)
        {
            // retrieve the cookie expected to be saved in the jar
            //
            edhttp::http_cookie::vector_t cookies(edhttp::cache::cookie_jar::get(c->get_name(), c->get_domain(), c->get_path()));
            CATCH_REQUIRE(cookies.size() >= 1);

            // it must be present in the list of cookies found in the response
            //
            // TODO: I think this may require work in case the cookie was a DELETE cookie
            //
            auto const it(response_cookies.find(cookies[0]));
            CATCH_REQUIRE(it != response_cookies.end());

            CATCH_REQUIRE(c->get_name() == cookies[0]->get_name());
            CATCH_REQUIRE(c->get_value() == cookies[0]->get_value());
            CATCH_REQUIRE(c->get_type() == cookies[0]->get_type());
            CATCH_REQUIRE(c->get_same_site() == cookies[0]->get_same_site());
            CATCH_REQUIRE(c->get_domain() == cookies[0]->get_domain());
            CATCH_REQUIRE(c->get_path() == cookies[0]->get_path());
            if(c->get_expires() == -1) // no expiration is represented by -1 -- also meaning that's a session cookie which disappear once done
            {
                // TODO: we need to pass a time_t value to the server so
                //       that way we can verify that it goes around 100%
                //       as expected
                //
                CATCH_REQUIRE(c->get_expires() == cookies[0]->get_expires());
            }
            CATCH_REQUIRE(c->get_secure() == cookies[0]->get_secure());
            CATCH_REQUIRE(c->get_http_only() == cookies[0]->get_http_only());
        }
    }
}


void expected_response_info::set_expected_protocol(edhttp::http_protocol_t protocol)
{
    f_expected_protocol = protocol;
}


void expected_response_info::set_expected_response_code(int response_code)
{
    f_expected_response_code = code;
}


void expected_response_info::set_expected_response_phrase(std::string const & response_phrase)
{
    f_expected_response_phrase = response_phrase;
}


void expected_response_info::set_expected_body(std::string const & body)
{
    f_expected_body = body;
}


void expected_response_info::add_expected_header(std::string const & name, std::string const & value)
{
    f_expected_headers.emplace_back(name, value);
}


void expected_response_info::add_expected_cookie(edhttp::http_cookie::pointer_t cookie)
{
    f_expected_cookies.push_back(cookie);
}









class response_handler
{
public:
    typedef std::shared_ptr<response_handler>       pointer_t;

    void                set_server_connection(server_connection::pointer_t server);
    void                set_client_connection(edhttp::http_client_connection::pointer_t client);
    void                add_next_request(edhttp::http_request::pointer_t request);

    bool                verify_response(edhttp::http_response::pointer_t response);

private:
    struct request_expected_response
    {
        typedef std::list<request_expected_response>    list_t;

        edhttp::http_request::pointer_t             f_request = edhttp::http_request::pointer_t();
        expected_response_info::pointer_t           f_expected_response = expected_response_info::pointer_t();
    };

    server_connection::pointer_t                f_server = server_connection::pointer_t();
    edhttp::http_client_connection::pointer_t   f_client = edhttp::http_client_connection::pointer_t();
    request_expected_response::list_t           f_next_requests = edhttp::http_request::list_t();

    edhttp::http_request::pointer_t             f_current_request = edhttp::http_request::pointer_t();
    expected_response_info::pointer_t           f_current_expected_response = expected_response_info::pointer_t();
};



server_connection::server_connection(addr::addr const & a)
    : tcp_server_connection(
          a
        , std::string()
        , std::string()
        , ed::mode_t::MODE_PLAIN
        , -1
        , true)
{
    set_name("test_http_server");
    set_keepalive();
    set_close_on_exec();
}


server_connection::~server_connection()
{
std::cerr << "--- server connection releasing server::client\n";
    ed::communicator::instance()->remove_connection(f_client);
}


void server_connection::process_accept()
{
    ed::tcp_bio_client::pointer_t s(accept());
    if(s == nullptr)
    {
        throw std::runtime_error("somehow server could not capture client.");
    }

    client_connection::pointer_t client(std::make_shared<client_connection>(this, s));
    if(!ed::communicator::instance()->add_connection(client))
    {
        throw std::runtime_error("could not add client connection to communicator.");
    }

    f_client = client;
}




client_connection::client_connection(server_connection * parent, ed::tcp_bio_client::pointer_t client)
    : tcp_server_client_connection(client)
    , f_parent(parent)
{
    set_name("test_http_server_client");
}


void client_connection::process_read()
{
    int const s(get_socket());
    if(s == -1)
    {
        throw std::runtime_error("process_read() called with a closed socket.");
    }

    char buf[4096];
    ssize_t r(read(buf, sizeof(buf)));
    if(r < 0)
    {
        throw std::runtime_error("process_read() could not read data from socket.");
    }

std::cerr << "--- read [" << libutf8::to_visible_ascii(std::string(buf, r)) << "] (" << r << " bytes)\n";

    std::stringstream ss;
    ss << "HTTP/1.1 200 OK\r\n";
    ss << "content-length:88\r\n";
    snapdev::timespec_ex const date(snapdev::now());
    ss << "date:" << date.to_string("%a, %d %b %Y %H:%M:%S GMT") << "\r\n";
    ss << "set-cookie:user-id=secret;domain=localhost;path=/;secure;httponly\r\n";
    ss << "alt-svc:h2=\":4003\";ma=3600\r\n";
    ss << "\r\n";
    ss << "<html><head><title>It worked</title></head><body><p>It finally worked.</p></body></html>";
    std::string const response(ss.str());
    write(response.data(), response.length());
}


void response_handler::set_server_connection(server_connection::pointer_t server)
{
    f_server = server;
}


void response_handler::set_client_connection(edhttp::http_client_connection::pointer_t client)
{
    f_client = client;
}


void response_handler::add_next_request(
      edhttp::http_request::pointer_t request
    , expected_response_info::pointer_t expected_response)
{
    if(f_request == nullptr)
    {
std::cerr << "--- send FIRST request...\n";
        f_current_request = request;
        f_current_expected_response = expected_response;
        f_client->send_request(f_request);
    }
    else
    {
        f_next_requests.emplace_back(request, expected_response);
    }
}


bool response_handler::verify_response(edhttp::http_response::pointer_t response)
{
    CATCH_REQUIRE(response->get_request() == f_current_request);

    // TODO: test the date properly... (we need to pass it so the server can send a specific date)
    //
    //CATCH_REQUIRE(response->get_original_header() == 
    //        "HTTP/1.1 200 OK\r\n"
    //        "content-length:88\r\n"
    //        "date:???\r\n"
    //        "\r\n");

    CATCH_REQUIRE(response->get_protocol() == edhttp::http_protocol_t::HTTP_PROTOCOL_1_1);
    CATCH_REQUIRE(response->get_response_code() == 200);
    CATCH_REQUIRE(response->get_reason_phrase() == "OK");
    CATCH_REQUIRE(response->has_header("Content-Length"));
    CATCH_REQUIRE(response->get_header("content-length") == "88");
    CATCH_REQUIRE(response->has_header("ALT-SVC"));
    CATCH_REQUIRE(response->get_header("alt-svc") == "h2=\":4003\";ma=3600");

    edhttp::http_cookie::vector_t response_cookies(response->get_cookies());
    CATCH_REQUIRE(response_cookies.size() == 1);

    edhttp::http_cookie::vector_t cookies(edhttp::cache::cookie_jar::get("user-id", "localhost", "/"));
    CATCH_REQUIRE(cookies.size() == 1);
    CATCH_REQUIRE(cookies[0] == response_cookies[0]);
std::cerr << "--- so we have exactly one item? " << cookies.size() << "\n";
    CATCH_REQUIRE(cookies[0]->get_name() == "user-id");
    CATCH_REQUIRE(cookies[0]->get_value() == "secret");
    CATCH_REQUIRE(cookies[0]->get_type() == edhttp::http_cookie_type_t::HTTP_COOKIE_TYPE_SESSION);
    CATCH_REQUIRE(cookies[0]->get_same_site() == edhttp::http_same_site_t::HTTP_SAME_SITE_UNKNOWN);
    CATCH_REQUIRE(cookies[0]->get_domain() == "localhost");
    CATCH_REQUIRE(cookies[0]->get_path() == "/");
    CATCH_REQUIRE(cookies[0]->get_expires() == -1); // no expiration is represented by -1 -- also meaning that's a session cookie which disappear once done
    CATCH_REQUIRE(cookies[0]->get_secure());
    CATCH_REQUIRE(cookies[0]->get_http_only());

    edhttp::buffer_t const & body(response->get_response());
    std::string const s(reinterpret_cast<char const *>(body.data()), body.size());
    CATCH_REQUIRE(s == "<html><head><title>It worked</title></head><body><p>It finally worked.</p></body></html>");
    CATCH_REQUIRE(s == response->get_response_as_string());

    if(f_next_requests.empty())
    {
        // we're done for now
        //
std::cerr << "--- verification done!\n";
        ed::communicator::instance()->remove_connection(f_client);
        f_client.reset();
        ed::communicator::instance()->remove_connection(f_server);
        f_server.reset();
    }
    else
    {
        // there are more requests, send the next one
        //
std::cerr << "--- send NEXT request...\n";
        f_request = f_next_request.front();
        f_client->send_request(f_request);
        f_next_request.pop();
    }

    return true;
}



} // no name namespace



CATCH_TEST_CASE("http_client", "[http][client]")
{
    CATCH_START_SECTION("http_client: connect as HTTP/1.1 and do a GET")
    {
        {
            addr::addr server_address(addr::localhost_ipv4());
            server_address.set_port(4001);
            server_connection::pointer_t server(std::make_shared<server_connection>(server_address));
            if(!ed::communicator::instance()->add_connection(server))
            {
                throw std::runtime_error("could not add server connection to communicator.");
            }

std::cerr << "--- creating the client...\n";
            edhttp::http_client_connection::pointer_t client(std::make_shared<edhttp::http_client_connection>());
std::cerr << "--- set client's name...\n";
            client->set_name("test_http_client");

std::cerr << "--- verify client's defaults...\n";
            // check defaults
            //
            CATCH_REQUIRE(client->get_keep_alive());
            CATCH_REQUIRE(client->get_allowed_http_protocols() == edhttp::ALLOWED_HTTP_ALL);
            CATCH_REQUIRE(client->get_http_connection_timeout() == edhttp::DEFAULT_CONNECTION_TIMEOUT);
            CATCH_REQUIRE(client->get_http_idle_timeout() == snapdev::timespec_ex());
            CATCH_REQUIRE(client->get_happy_eyeballs_delay() == edhttp::DEFAULT_HAPPY_EYEBALLS_DELAY);
            CATCH_REQUIRE(client->get_maximum_connection_attempts() == edhttp::MAXIMUM_CONNECTION_ATTEMPTS_DEFAULT);
            CATCH_REQUIRE(client->get_maximum_header_size() == edhttp::MAXIMUM_HEADER_SIZE);

            // force HTTP/1.1 only for this test
            //
std::cerr << "--- set protocols...\n";
            client->set_allowed_http_protocols(edhttp::ALLOWED_HTTP_PROTOCOL_1_1);
            CATCH_REQUIRE(client->get_allowed_http_protocols() == edhttp::ALLOWED_HTTP_PROTOCOL_1_1);
            CATCH_REQUIRE(ed::communicator::instance()->add_connection(client));

std::cerr << "--- create request...\n";
            edhttp::http_request::pointer_t request(std::make_shared<edhttp::http_request>());
            request->set_host("localhost");
            request->set_port(4001);
std::cerr << "--- set callback...\n";

            response_handler::pointer_t rh(std::make_shared<response_handler>());
            rh->set_server_connection(server);
            rh->set_client_connection(client);

            expected_response_info::pointer_t expected_response(std::make_shared<expected_response_info>());
            expected_response->set_expected_protocol(edhttp::http_protocol_t::HTTP_PROTOCOL_1_1);
            expected_response->set_expected_response_code(http_response_code_t::HTTP_RESPONSE_CODE_OK);
            expected_response->set_expected_body("<html><head><title>It worked</title></head><body><p>It finally worked.</p></body></html>");
            expected_response->add_expected_header("alt-svc", "h2=\":4003\";ma=3600");
            expected_response->add_expected_header("content-length", "88");

            edhttp::http_cookie::pointer_t expected_cookie(std::make_shared<edhttp::http_cookie>("user-id", "secret"));
            expected_cookie->set_domain("localhost");
            expected_cookie->set_secure();
            expected_cookie->set_http_only();
            expected_response->add_expected_cookie(expected_cookie);

            rh->add_next_request(request, expected_response);

            request->add_response_callback(std::bind(&response_handler::verify_response, rh, std::placeholders::_1));

            // prepare a second request which is expected to send the cookie
            // to the server and the server can react to that
            //
            edhttp::http_request::pointer_t second_request(std::make_shared<edhttp::http_request>());
            second_request->set_host("localhost");
            second_request->set_port(4001);
            second_request->set_path("book"); // this path is always viewed as an absolute path
            second_request->set_query_option("count", 30);

            expected_response_info::pointer_t second_expected_response(std::make_shared<expected_response_info>());
            second_expected_response->set_expected_protocol(edhttp::http_protocol_t::HTTP_PROTOCOL_1_1);
            second_expected_response->set_expected_response_code(http_response_code_t::HTTP_RESPONSE_CODE_OK);
            second_expected_response->set_expected_body("<html><head><title>It worked</title></head><body><p>It finally worked.</p></body></html>");
            second_expected_response->add_expected_header("alt-svc", "h2=\":4003\";ma=3600");
            second_expected_response->add_expected_header("content-length", "88");

            edhttp::http_cookie::pointer_t second_expected_cookie(std::make_shared<edhttp::http_cookie>("user-id", "secret"));
            second_expected_cookie->set_domain("localhost");
            second_expected_cookie->set_secure();
            second_expected_cookie->set_http_only();
            second_expected_response->add_expected_cookie(second_expected_cookie);

            rh->add_next_request(second_request, second_expected_response);

            second_request->add_response_callback(std::bind(&response_handler::verify_response, rh, std::placeholders::_1));
        }

std::cerr << "--- run() all of that\n";
        ed::communicator::instance()->run();
std::cerr << "--- done!?\n";
    }
    CATCH_END_SECTION()
}


CATCH_TEST_CASE("http_client_error", "[http][client][error]")
{
    CATCH_START_SECTION("http_client_error: various errors (TBD)")
    {
        CATCH_REQUIRE(true);
    }
    CATCH_END_SECTION()
}


// vim: ts=4 sw=4 et
