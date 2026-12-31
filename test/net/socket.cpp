/**
 * Copyright (c) 2011-2026 libbitcoin developers
 *
 * This file is part of libbitcoin.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "../test.hpp"

#include <future>

BC_AUTO_TEST_SUITE(socket_tests)

class socket_accessor
  : public network::socket
{
public:
    using socket::socket;

    const io::strand& get_strand() const NOEXCEPT
    {
        return strand_;
    }

    const config::endpoint& get_endpoint() const NOEXCEPT
    {
        return endpoint_;
    }

    const config::address& get_address() const NOEXCEPT
    {
        return address_;
    }

    size_t get_maximum_request() const NOEXCEPT
    {
        return maximum_;
    }

    // Call must be stranded.
    bool is_base1() const NOEXCEPT
    {
        return is_base();
    }

    // Call must be stranded.
    void async_read_some1(const io::mutable_buffer& buffer,
        const count_handler& handler) NOEXCEPT
    {
        async_read_some(buffer, handler);
    }
};

BC_AUTO_TEST_CASE(socket__construct__default__closed_not_stopped_expected)
{
    const logger log{};
    threadpool pool(1);
    constexpr auto maximum = 42u;
    connector::parameters params
    {
        .maximum_request = maximum,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };

    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));

    BC_REQUIRE(!instance->stranded());
    BC_REQUIRE(&instance->get_strand() == &instance->strand());
    BC_REQUIRE(instance->get_endpoint() == instance->endpoint());
    BC_REQUIRE(!instance->get_endpoint().is_address());
    BC_REQUIRE(instance->get_address() == instance->address());
    BC_REQUIRE(instance->get_address() == config::address{});
    BC_REQUIRE_EQUAL(instance->get_maximum_request(), maximum);
    BC_REQUIRE(instance->binding() == config::endpoint{});
    BC_REQUIRE_EQUAL(instance->slot(), max_size_t);
    instance->stop();
}

BC_AUTO_TEST_CASE(socket__accept__cancel_acceptor__channel_stopped)
{
    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 42u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };

    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));
    io::strand strand(pool.service().get_executor());
    io::acceptor acceptor(strand);

    code ec;
    const io::endpoint endpoint{ system::ip::ipv6{}, 42 };

    acceptor.open(io::tcp::of(endpoint), ec);
    BC_REQUIRE(!ec);

    acceptor.set_option(io::reuse_address{ true }, ec);
    BC_REQUIRE(!ec);

    // Result codes inconsistent due to context.
    acceptor.bind(endpoint, ec);
    ////BC_REQUIRE(!ec);

    // Result codes inconsistent due to context.
    acceptor.listen(ec);
    ////BC_REQUIRE(!ec);

    instance->accept(acceptor, [instance](const code& ec)
    {
        // Acceptor cancellation sets channel_stopped and unspecified address.
        BC_REQUIRE_EQUAL(ec, error::operation_canceled);
        BC_REQUIRE(!instance->get_endpoint().is_address());
    });

    // Stopping the socket does not cancel the acceptor but precludes assertion.
    instance->stop();

    // Acceptor must be canceled to release/invoke accept handler.
    // Same effect as network::acceptor::stop.
    io::post(strand, [&]() NOEXCEPT
    {
        code ignore;
        acceptor.cancel(ignore);
    });

    pool.stop();
    BC_REQUIRE(pool.join());
}

////// Test is a race condition, periodically fails.
////BC_AUTO_TEST_CASE(socket__connect__invalid__error)
////{
////    const logger log{};
////    threadpool pool(2);
////    connector::parameters params
////    {
////        .maximum_request = 42u,
////        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
////    };
////
////    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));
////    io::strand strand(pool.service().get_executor());
////
////    const io::endpoint endpoint{ system::ip::ipv6{}, 42 };
////    io::endpoints endpoints;
////    endpoints.create(endpoint, "bogus.xxx", "service");
////
////    instance->connect(endpoints, [instance](const code& ec)
////    {
////        // Socket cancellation sets channel_stopped and default ipv6 authority.
////        // TODO: 3 (ERROR_PATH_NOT_FOUND) code gets mapped to unknown.
////        ////BC_REQUIRE(ec == error::unknown || ec == error::channel_stopped);
////
////        // gcc/ubuntu (one time in CI):
////        // fatal error: in "socket_tests/socket__connect__invalid__error":
////        // std::length_error: basic_string::_M_create
////        BC_REQUIRE(ec);
////
////        // Default authority string inconsistent due to context.
////        ////BC_REQUIRE_EQUAL(instance->get_authority().to_string(), "[::ffff:0:0]");
////        ////BC_REQUIRE_EQUAL(instance->get_authority().to_string(), "0.0.0.0");
////    });
////
////    // Test race.
////    std::this_thread::sleep_for(microseconds(1));
////
////    // Stopping the socket cancels connection attempt, but should fail first.
////    // Delay above increases chance that connect fail will win consistently.
////    instance->stop();
////
////    pool.stop();
////    BC_REQUIRE(pool.join());
////}
////
////BC_AUTO_TEST_CASE(socket__read_some__disconnected__error)
////{
////    const logger log{};
////    threadpool pool(2);
////    connector::parameters params
////    {
////        .maximum_request = 42u,
////        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
////    };
////
////    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));
////
////    system::data_array<42> data{};
////    instance->read_some(io::mutable_buffer{ data.data(), data.size() },
////        [instance](const code& ec, size_t size)
////        {
////            // 10009 (WSAEBADF, invalid file handle) gets mapped to bad_stream.
////            BC_REQUIRE_EQUAL(ec, error::bad_stream);
////            BC_REQUIRE_EQUAL(size, zero);
////        });
////
////    // Test race.
////    std::this_thread::sleep_for(microseconds(1));
////
////    // Stopping the socket precludes assertion.
////    instance->stop();
////
////    pool.stop();
////    BC_REQUIRE(pool.join());
////}

BC_AUTO_TEST_CASE(socket__read__disconnected__error)
{
    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 42u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };

    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));

    system::data_array<42> data;
    instance->tcp_read({ data.data(), data.size() },
        [instance](const code& ec, size_t size)
        {
            // 10009 (WSAEBADF, invalid file handle) gets mapped to bad_stream.
            BC_REQUIRE_EQUAL(ec, error::bad_stream);
            BC_REQUIRE_EQUAL(size, zero);
        });

    // Test race.
    std::this_thread::sleep_for(microseconds(1));

    // Stopping the socket precludes assertion.
    instance->stop();

    pool.stop();
    BC_REQUIRE(pool.join());
}

BC_AUTO_TEST_CASE(socket__write__disconnected__bad_stream)
{
    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 42u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };

    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));

    system::data_array<42> data;
    instance->tcp_write({ data.data(), data.size() },
        [instance](const code& ec, size_t size)
        {
            // 10009 (WSAEBADF, invalid file handle) gets mapped to bad_stream.
            BC_REQUIRE_EQUAL(ec, error::bad_stream);
            BC_REQUIRE_EQUAL(size, zero);
        });

    // Test race.
    std::this_thread::sleep_for(microseconds(1));

    // Stopping the socket precludes assertion.
    instance->stop();

    pool.stop();
    BC_REQUIRE(pool.join());
}

BC_AUTO_TEST_CASE(socket__connect__bound_loopback__binding_expected)
{
    using namespace std::chrono_literals;

    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 42u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };

    // Bind a loopback acceptor on an ephemeral port.
    io::strand accept_strand(pool.service().get_executor());
    io::acceptor acceptor(accept_strand);
    code ec{};
    const auto bind_endpoint = test::loopback();

    acceptor.open(io::tcp::of(bind_endpoint), ec);
    BC_REQUIRE(!ec);
    acceptor.bind(bind_endpoint, ec);
    BC_REQUIRE(!ec);
    acceptor.listen(ec);
    BC_REQUIRE(!ec);
    const auto port = acceptor.local_endpoint().port();

    const auto server = std::make_shared<socket_accessor>(log, pool.service(), params);
    const auto accept_result = std::make_shared<std::promise<code>>();
    auto accept_future = accept_result->get_future();
    server->accept(acceptor, [=](const code& accept_ec) NOEXCEPT
    {
        accept_result->set_value(accept_ec);
    });

    params.bind = test::loopback(0);
    const auto client = std::make_shared<socket_accessor>(log, pool.service(), params, config::address{}, config::endpoint{}, false);
    const auto peer = test::loopback(port);
    const io::endpoints range{ peer };

    const auto connect_result = std::make_shared<std::promise<code>>();
    auto connect_future = connect_result->get_future();
    client->connect(range, [=](const code& connect_ec) NOEXCEPT
    {
        connect_result->set_value(connect_ec);
    });

    BC_REQUIRE(connect_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(connect_future.get(), error::success);
    BC_REQUIRE(accept_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(accept_future.get(), error::success);
    BC_REQUIRE_EQUAL(client->binding().host(), "127.0.0.1");
    BC_REQUIRE_NE(client->binding().port(), 0u);
    BC_REQUIRE_EQUAL(client->get_address().to_host(), "127.0.0.1");

    client->stop();
    server->stop();
    pool.stop();
    BC_REQUIRE(pool.join());
}

BC_AUTO_TEST_CASE(socket__connect__bound_family_mismatch__resolve_failed)
{
    using namespace std::chrono_literals;

    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 42u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer,
        .bind = test::loopback(0)
    };

    const auto client = std::make_shared<socket_accessor>(log, pool.service(), params, config::address{}, config::endpoint{}, false);
    const auto peer = test::loopback_v6(42);
    const io::endpoints range{ peer };

    const auto connect_result = std::make_shared<std::promise<code>>();
    auto connect_future = connect_result->get_future();
    client->connect(range, [=](const code& connect_ec) NOEXCEPT
    {
        connect_result->set_value(connect_ec);
    });

    BC_REQUIRE(connect_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(connect_future.get(), error::resolve_failed);

    client->stop();
    pool.stop();
    BC_REQUIRE(pool.join());
}

BC_AUTO_TEST_CASE(socket__connect__bound_unavailable__net_unreachable)
{
    using namespace std::chrono_literals;

    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 42u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer,
        .bind = { test::address("192.0.2.1"), 0 }
    };

    const auto client = std::make_shared<socket_accessor>(log, pool.service(), params, config::address{}, config::endpoint{}, false);
    const auto peer = test::loopback(42);
    const io::endpoints range{ peer };

    const auto connect_result = std::make_shared<std::promise<code>>();
    auto connect_future = connect_result->get_future();
    client->connect(range, [=](const code& connect_ec) NOEXCEPT
    {
        connect_result->set_value(connect_ec);
    });

    BC_REQUIRE(connect_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(connect_future.get(), error::net_unreachable);

    client->stop();
    pool.stop();
    BC_REQUIRE(pool.join());
}

// socket::async_write passes finish = !out->more, so only final body_write()
// chunk closes websocket message. Blocking websocket client is ground truth:
// its read() returns only once full message (finish) is received, so single
// read() assembling entire multi-chunk body proves chunks were sent as one
// multi-frame message rather than as several.
BC_AUTO_TEST_CASE(socket__body_write__websocket_multiple_chunks__single_message)
{
    using namespace std::chrono_literals;

    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 1'000'000u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };

    // Bind a loopback acceptor on an ephemeral port.
    io::strand accept_strand(pool.service().get_executor());
    io::acceptor acceptor(accept_strand);
    code ec{};
    const auto bind_endpoint = test::loopback();

    acceptor.open(io::tcp::of(bind_endpoint), ec);
    BC_REQUIRE(!ec);
    acceptor.set_option(io::reuse_address(true), ec);
    BC_REQUIRE(!ec);
    acceptor.bind(bind_endpoint, ec);
    BC_REQUIRE(!ec);
    acceptor.listen(ec);
    BC_REQUIRE(!ec);
    const auto port = acceptor.local_endpoint().port();

    const auto server = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));
    const auto buffer = std::make_shared<http::flat_buffer>();
    const auto request = std::make_shared<http::request>();

    // Small size_hint relative to payload forces writer.get() across many
    // passes, i.e. many socket::async_write calls for one logical body.
    json::body<>::value_type content{};
    content.model = system::json::object{ { "key", std::string(4000, 'x') } };
    content.size_hint = 32;
    const auto expected = system::json::serialize(content.model);

    const auto response = std::make_shared<http::response>();
    response->result(http::status::ok);
    response->body() = std::move(content);

    const auto accept_result = std::make_shared<std::promise<code>>();
    const auto upgrade_result = std::make_shared<std::promise<code>>();
    const auto switch_result = std::make_shared<std::promise<code>>();
    const auto write_result = std::make_shared<std::promise<code>>();
    auto accept_future = accept_result->get_future();
    auto upgrade_future = upgrade_result->get_future();
    auto switch_future = switch_result->get_future();
    auto write_future = write_result->get_future();

    // Each stage records unconditionally, results asserted after join.
    server->accept(acceptor,
        [=](const code& accept_ec) mutable
        {
            accept_result->set_value(accept_ec);
            server->http_read(*buffer, *request,
                [=](const code& read_ec, size_t) mutable
                {
                    // The upgrade request is published, accept sends the 101.
                    upgrade_result->set_value(read_ec);
                    server->accept_websocket(*buffer, *request, {},
                        [=](const code& switch_ec) NOEXCEPT
                        {
                            switch_result->set_value(switch_ec);
                            server->body_write(std::move(*response),
                                [=](const code& write_ec, size_t) NOEXCEPT
                                {
                                    write_result->set_value(write_ec);
                                });
                        });
                });
        });

    // Real (blocking) websocket client, independent of the code under test.
    io::context client_service;
    io::socket raw(client_service);
    code client_ec{};
    raw.connect(test::loopback(port), client_ec);
    BC_REQUIRE(!client_ec);

    ws::client<io::socket> client{ raw };
    client_ec = client.handshake("127.0.0.1", "/");
    BC_REQUIRE(!client_ec);

    // One blocking read of a "complete message" must assemble every chunk.
    http::flat_buffer read_buffer{};
    client_ec = client.read(read_buffer);
    BC_REQUIRE(!client_ec);
    BC_REQUIRE(!client.binary());

    const auto received = test::to_string(read_buffer.data());
    BC_REQUIRE_EQUAL(received, expected);

    BC_REQUIRE(accept_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(accept_future.get(), error::success);
    BC_REQUIRE(upgrade_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(upgrade_future.get(), error::upgrade);
    BC_REQUIRE(switch_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(switch_future.get(), error::success);
    BC_REQUIRE(write_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(write_future.get(), error::success);

    server->stop();
    pool.stop();
    BC_REQUIRE(pool.join());
}

BC_AUTO_TEST_CASE(socket__http_write__json_body__serialized_body_received)
{
    using namespace std::chrono_literals;

    const logger log{};
    threadpool pool(2);
    connector::parameters params
    {
        .maximum_request = 1'000'000u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };

    // Bind a loopback acceptor on an ephemeral port.
    io::strand accept_strand(pool.service().get_executor());
    io::acceptor acceptor(accept_strand);
    code ec{};
    const auto bind_endpoint = test::loopback();

    acceptor.open(io::tcp::of(bind_endpoint), ec);
    BC_REQUIRE(!ec);
    acceptor.set_option(io::reuse_address(true), ec);
    BC_REQUIRE(!ec);
    acceptor.bind(bind_endpoint, ec);
    BC_REQUIRE(!ec);
    acceptor.listen(ec);
    BC_REQUIRE(!ec);
    const auto port = acceptor.local_endpoint().port();

    const auto server = std::make_shared<socket_accessor>(log, pool.service(), std::move(params));
    const auto buffer = std::make_shared<http::flat_buffer>();
    const auto request = std::make_shared<http::request>();

    // The payload exceeds the write buffer, so the body is write chunked.
    json::body<>::value_type content{};
    content.model = system::json::object{ { "key", std::string(100'000, 'x') } };
    const auto expected = system::json::serialize(content.model);

    const auto response = std::make_shared<http::response>();
    response->result(http::status::ok);
    response->body() = std::move(content);
    response->prepare_payload();

    const auto accept_result = std::make_shared<std::promise<code>>();
    const auto read_result = std::make_shared<std::promise<code>>();
    const auto write_result = std::make_shared<std::promise<code>>();
    auto accept_future = accept_result->get_future();
    auto read_future = read_result->get_future();
    auto write_future = write_result->get_future();

    // Each stage records unconditionally, results asserted after join.
    server->accept(acceptor,
        [=](const code& accept_ec) mutable
        {
            accept_result->set_value(accept_ec);
            server->http_read(*buffer, *request,
                [=](const code& read_ec, size_t) mutable
                {
                    read_result->set_value(read_ec);
                    server->http_write(std::move(*response), false,
                        [=](const code& write_ec, size_t) NOEXCEPT
                        {
                            write_result->set_value(write_ec);
                        });
                });
        });

    // Real (blocking) http client, independent of the code under test.
    io::context client_service;
    io::socket client(client_service);
    code client_ec{};
    client.connect(test::loopback(port), client_ec);
    BC_REQUIRE(!client_ec);

    http::message<true, http::empty_body> get{ http::verb::get, "/", http::version_1_1 };
    get.set(http::field::host, "127.0.0.1");
    http::write(client, get, client_ec);
    BC_REQUIRE(!client_ec);

    // One blocking read must assemble every chunk of the json body.
    http::flat_buffer read_buffer{};
    http::message<false, http::string_body> received{};
    http::read(client, read_buffer, received, client_ec);
    BC_REQUIRE(!client_ec);
    BC_REQUIRE_EQUAL(received.result_int(), 200u);
    BC_REQUIRE_EQUAL(received.body(), expected);

    BC_REQUIRE(accept_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(accept_future.get(), error::success);
    BC_REQUIRE(read_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(read_future.get(), error::success);
    BC_REQUIRE(write_future.wait_for(2s) == std::future_status::ready);
    BC_REQUIRE_EQUAL(write_future.get(), error::success);

    server->stop();
    pool.stop();
    BC_REQUIRE(pool.join());
}

// loopback
// ----------------------------------------------------------------------------

static const p2ps::context mainnet_context{ 0xd9b4bef9 };

template <typename Type>
class awaiter
{
public:
    void set(const Type& value) const
    {
        promise_->set_value(value);
    }

    Type get() const
    {
        using namespace std::chrono_literals;
        BC_REQUIRE(future_.wait_for(10s) == std::future_status::ready);
        return future_.get();
    }

private:
    std::shared_ptr<std::promise<Type>> promise_
    {
        std::make_shared<std::promise<Type>>()
    };
    std::shared_future<Type> future_{ promise_->get_future().share() };
};

struct acceptor_fixture
{
    DELETE_COPY_MOVE(acceptor_fixture);

    acceptor_fixture()
    {
        code ec{};
        acceptor.open(io::tcp::of(test::loopback()), ec);
        BC_REQUIRE(!ec);
        acceptor.bind(test::loopback(), ec);
        BC_REQUIRE(!ec);
        acceptor.listen(ec);
        BC_REQUIRE(!ec);
        open_endpoint = acceptor.local_endpoint();
    }

    ~acceptor_fixture()
    {
        pool.stop();
        BC_REQUIRE(pool.join());
    }

    std::shared_ptr<socket_accessor> accept(const socket::parameters& params,
        const awaiter<code>& accepted, bool proxied=false)
    {
        const auto instance = std::make_shared<socket_accessor>(log,
            pool.service(), params, proxied);
        instance->accept(acceptor, [=](const code& ec) NOEXCEPT
        {
            accepted.set(ec);
        });

        code ec{};
        client.connect(open_endpoint, ec);
        BC_REQUIRE(!ec);
        return instance;
    }

    std::shared_ptr<socket_accessor> connect(const socket::parameters& params,
        const std::vector<io::endpoint>& peers,
        const awaiter<code>& connected)
    {
        const auto instance = std::make_shared<socket_accessor>(log,
            pool.service(), params, config::address{}, config::endpoint{},
            false);
        const io::endpoints range{ peers };
        instance->connect(range, [=](const code& ec) NOEXCEPT
        {
            connected.set(ec);
        });

        return instance;
    }

    const logger log{};
    threadpool pool{ 2 };
    io::strand strand{ pool.service().get_executor() };
    io::acceptor acceptor{ strand };
    io::context service{};
    io::socket client{ service };
    io::endpoint open_endpoint{};
    const io::endpoint closed_endpoint{ test::refuser() };
    const socket::parameters clear
    {
        .maximum_request = 42u,
        .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
    };
};

BC_FIXTURE_TEST_CASE(socket__service__default__expected, acceptor_fixture)
{
    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), clear);
    BC_REQUIRE(&instance->service() == &pool.service());
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__set_address__stranded__address_and_endpoint_set, acceptor_fixture)
{
    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), clear);
    const config::address expected{ io::endpoint{ test::address("1.2.3.4"), 42 } };
    const awaiter<bool> set{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        instance->set_address(expected);
        set.set(true);
    });

    BC_REQUIRE(set.get());
    BC_REQUIRE(instance->address() == expected);
    BC_REQUIRE_EQUAL(instance->endpoint().port(), 42u);
    BC_REQUIRE_EQUAL(instance->endpoint().host(), "1.2.3.4");
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__accept__proxied__success_endpoint_set, acceptor_fixture)
{
    const awaiter<code> accepted{};
    const auto instance = accept(clear, accepted, true);

    BC_REQUIRE_EQUAL(accepted.get(), error::success);
    BC_REQUIRE_EQUAL(instance->endpoint().port(), client.local_endpoint().port());
    BC_REQUIRE_EQUAL(instance->binding().port(), open_endpoint.port());
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__accept__not_listening__invalid_configuration, acceptor_fixture)
{
    io::acceptor unlistened{ strand };
    code ec{};
    unlistened.open(io::tcp::of(test::loopback()), ec);
    BC_REQUIRE(!ec);
    unlistened.bind(test::loopback(), ec);
    BC_REQUIRE(!ec);

    const awaiter<code> accepted{};
    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), clear);
    instance->accept(unlistened, [=](const code& accept_ec) NOEXCEPT
    {
        accepted.set(accept_ec);
    });

    BC_REQUIRE_EQUAL(accepted.get(), error::invalid_configuration);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__async_read_some__client_sent__base_expected, acceptor_fixture)
{
    const awaiter<code> accepted{};
    const auto instance = accept(clear, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    char byte{};
    const awaiter<bool> base{};
    const awaiter<code> read{};
    io::post(instance->strand(), [=, &byte]() NOEXCEPT
    {
        base.set(instance->is_base1());
        instance->async_read_some1({ &byte, 1 }, [=](const code& ec, size_t) NOEXCEPT
        {
            read.set(ec);
        });
    });

    code ec{};
    io::write(client, io::buffer("x", 1), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(base.get());
    BC_REQUIRE_EQUAL(read.get(), error::success);
    BC_REQUIRE_EQUAL(byte, 'x');
    instance->stop();
}

static std::string request_with_field(size_t size)
{
    return "GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nX-Big: " +
        std::string(size, 'a') + "\r\n\r\n";
}

BC_FIXTURE_TEST_CASE(socket__http_read__field_below_header_limit__success, acceptor_fixture)
{
    auto params = clear;
    params.maximum_request = 4'000'000u;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const auto buffer = std::make_shared<http::flat_buffer>();
    const auto request = std::make_shared<http::request>();
    const awaiter<code> read{};
    instance->http_read(*buffer, *request, [=](const code& ec, size_t) NOEXCEPT
    {
        read.set(ec);
    });

    code ec{};
    io::write(client, io::buffer(request_with_field(1'000)), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(read.get(), error::success);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__http_read__header_above_header_limit__header_limit, acceptor_fixture)
{
    auto params = clear;
    params.maximum_request = 4'000'000u;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const auto buffer = std::make_shared<http::flat_buffer>();
    const auto request = std::make_shared<http::request>();
    const awaiter<code> read{};
    instance->http_read(*buffer, *request, [=](const code& ec, size_t) NOEXCEPT
    {
        read.set(ec);
    });

    code ec{};
    io::write(client, io::buffer(request_with_field(maximum_http_header)), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(read.get(), error::header_limit);
    instance->stop();
}

// A field above 65533 bytes is rejected by the header limit.
BC_FIXTURE_TEST_CASE(socket__http_read__field_above_field_limit__header_limit, acceptor_fixture)
{
    auto params = clear;
    params.maximum_request = 4'000'000u;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const auto buffer = std::make_shared<http::flat_buffer>();
    const auto request = std::make_shared<http::request>();
    const awaiter<code> read{};
    instance->http_read(*buffer, *request, [=](const code& ec, size_t) NOEXCEPT
    {
        read.set(ec);
    });

    // Unread remainder may exceed socket buffer, so write may block until stop.
    auto writer = std::async(std::launch::async, [&]() NOEXCEPT
    {
        code ignore{};
        io::write(client, io::buffer(request_with_field(200'000)), ignore);
    });

    BC_REQUIRE_EQUAL(read.get(), error::header_limit);
    instance->stop();
    writer.wait();
}

BC_FIXTURE_TEST_CASE(socket__rpc_read__websocket_complete_message__success, acceptor_fixture)
{
    auto params = clear;
    params.maximum_request = 1'000u;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const auto buffer = std::make_shared<http::flat_buffer>();
    const auto upgrade = std::make_shared<http::request>();
    const auto request = std::make_shared<rpc::request>();
    const awaiter<code> upgraded{};
    const awaiter<code> read{};
    instance->http_read(*buffer, *upgrade, [=](const code&, size_t) NOEXCEPT
    {
        instance->accept_websocket(*buffer, *upgrade, {}, [=](const code& upgrade_ec) NOEXCEPT
        {
            upgraded.set(upgrade_ec);
            instance->rpc_read(*buffer, *request, [=](const code& read_ec, size_t) NOEXCEPT
            {
                read.set(read_ec);
            });
        });
    });

    code ec{};
    ws::client<io::socket> websocket{ client };
    ec = websocket.handshake("127.0.0.1", "/");
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(upgraded.get(), error::success);
    ec = websocket.write(R"({"jsonrpc":"2.0","id":1,"method":"x","params":[]})");
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(read.get(), error::success);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__rpc_read__websocket_incomplete_message__incomplete, acceptor_fixture)
{
    auto params = clear;
    params.maximum_request = 1'000u;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const auto buffer = std::make_shared<http::flat_buffer>();
    const auto upgrade = std::make_shared<http::request>();
    const auto request = std::make_shared<rpc::request>();
    const awaiter<code> upgraded{};
    const awaiter<code> read{};
    instance->http_read(*buffer, *upgrade, [=](const code&, size_t) NOEXCEPT
    {
        instance->accept_websocket(*buffer, *upgrade, {}, [=](const code& upgrade_ec) NOEXCEPT
        {
            upgraded.set(upgrade_ec);
            instance->rpc_read(*buffer, *request, [=](const code& read_ec, size_t) NOEXCEPT
            {
                read.set(read_ec);
            });
        });
    });

    code ec{};
    ws::client<io::socket> websocket{ client };
    ec = websocket.handshake("127.0.0.1", "/");
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(upgraded.get(), error::success);
    ec = websocket.write(R"({"id":1)");
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(read.get(), error::incomplete);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__datagram__clear__false, acceptor_fixture)
{
    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), clear);
    BC_REQUIRE(!instance->datagram());
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__tcp_write__udp__datagram_received, acceptor_fixture)
{
    io::socket receiver{ service };
    code opened{};
    code bound{};
    receiver.open(io::udp::of(test::loopback()), opened);
    receiver.bind(test::loopback(), bound);

    auto params = clear;
    params.context = settings::udp{};
    const std::string sent{ "bs.test:1|c" };
    std::string received(64, '\0');
    const awaiter<code> connected{};
    const awaiter<code> wrote{};
    const auto instance = connect(params, { receiver.local_endpoint() }, connected);
    const auto connect_ec = connected.get();
    instance->tcp_write(io::buffer(sent), [=](const code& ec, size_t) NOEXCEPT { wrote.set(ec); });
    const auto write_ec = wrote.get();
    code read_ec{};
    const auto size = receiver.read_some(io::buffer(received), read_ec);
    const auto datagram = instance->datagram();
    const auto peer = instance->address().port();
    instance->stop();

    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(bound, error::success);
    BC_REQUIRE_EQUAL(connect_ec, error::success);
    BC_REQUIRE_EQUAL(write_ec, error::success);
    BC_REQUIRE_EQUAL(read_ec, error::success);
    BC_REQUIRE_EQUAL(received.substr(0, size), sent);
    BC_REQUIRE_EQUAL(peer, receiver.local_endpoint().port());
    BC_REQUIRE(datagram);
}

BC_FIXTURE_TEST_CASE(socket__connect__udp_bound__binding_expected, acceptor_fixture)
{
    io::socket receiver{ service };
    code opened{};
    code bound{};
    receiver.open(io::udp::of(test::loopback()), opened);
    receiver.bind(test::loopback(), bound);

    auto params = clear;
    params.context = settings::udp{};
    params.bind = test::loopback(0);
    const awaiter<code> connected{};
    const auto instance = connect(params, { receiver.local_endpoint() }, connected);
    const auto connect_ec = connected.get();
    const auto binding = instance->binding();
    instance->stop();

    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(bound, error::success);
    BC_REQUIRE_EQUAL(connect_ec, error::success);
    BC_REQUIRE_EQUAL(binding.host(), "127.0.0.1");
    BC_REQUIRE_NE(binding.port(), 0u);
}

BC_FIXTURE_TEST_CASE(socket__connect__refused__connection_refused, acceptor_fixture)
{
    const awaiter<code> connected{};
    const auto instance = connect(clear, { closed_endpoint }, connected);

    BC_REQUIRE_EQUAL(connected.get(), error::connection_refused);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__connect__bound_first_refused__second_connected, acceptor_fixture)
{
    auto params = clear;
    params.bind = test::loopback(0);
    const awaiter<code> connected{};
    const auto instance = connect(params, { closed_endpoint, open_endpoint }, connected);

    BC_REQUIRE_EQUAL(connected.get(), error::success);
    BC_REQUIRE_EQUAL(instance->binding().host(), "127.0.0.1");
    BC_REQUIRE_EQUAL(instance->address().port(), open_endpoint.port());
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__accept__p2ps_v1_prefix__success_unencrypted, acceptor_fixture)
{
    static const system::data_chunk prefix{ 0xf9, 0xbe, 0xb4, 0xd9, 'v', 'e', 'r', 's', 'i', 'o', 'n', 0x00, 0x00, 0x00, 0x00, 0x00 };
    auto params = clear;
    params.context = std::cref(mainnet_context);
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);

    code ec{};
    io::write(client, io::buffer(prefix), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const awaiter<bool> encrypted{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        encrypted.set(instance->encrypted());
    });

    BC_REQUIRE(!encrypted.get());
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__accept__p2ps_v2_prefix_disconnected__peer_disconnect, acceptor_fixture)
{
    static const system::data_chunk prefix(p2ps::stream::detection_size, 0x42);
    auto params = clear;
    params.context = std::cref(mainnet_context);
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);

    code ec{};
    io::write(client, io::buffer(prefix), ec);
    BC_REQUIRE(!ec);
    client.shutdown(io::socket::shutdown_type::send, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(accepted.get(), error::peer_disconnect);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__accept__p2ps_handshake_timeout__stopped, acceptor_fixture)
{
    auto params = clear;
    params.context = std::cref(mainnet_context);
    params.connect_timeout = milliseconds(10);
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);

    // The stop's shutdown may complete the pending read with end of file.
    const auto ec = accepted.get();
    BC_REQUIRE(ec == error::operation_canceled || ec == error::peer_disconnect);
    BC_REQUIRE(instance->stopped());
}

BC_FIXTURE_TEST_CASE(socket__connect__p2ps_responder_disconnected__peer_disconnect, acceptor_fixture)
{
    io::acceptor raw{ service };
    code ec{};
    raw.open(io::tcp::of(test::loopback()), ec);
    BC_REQUIRE(!ec);
    raw.bind(test::loopback(), ec);
    BC_REQUIRE(!ec);
    raw.listen(ec);
    BC_REQUIRE(!ec);
    const auto raw_endpoint = raw.local_endpoint();

    auto params = clear;
    params.context = std::cref(mainnet_context);
    const awaiter<code> connected{};
    const auto instance = connect(params, { raw_endpoint }, connected);

    io::socket responder{ service };
    raw.accept(responder, ec);
    BC_REQUIRE(!ec);

    system::data_array<64> key{};
    io::read(responder, io::buffer(key), ec);
    BC_REQUIRE(!ec);
    responder.shutdown(io::socket::shutdown_type::send, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(connected.get(), error::peer_disconnect);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__lazy_stop__clear__stopped_client_end_of_file, acceptor_fixture)
{
    const awaiter<code> accepted{};
    const auto instance = accept(clear, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    instance->lazy_stop();
    BC_REQUIRE(instance->stopped());

    char byte{};
    code ec{};
    client.read_some(io::buffer(&byte, 1), ec);
    BC_REQUIRE(ec == error::peer_disconnect);
}

// hold
// ----------------------------------------------------------------------------

BC_FIXTURE_TEST_CASE(socket__holding__default__false, acceptor_fixture)
{
    const auto instance = std::make_shared<socket_accessor>(log, pool.service(), clear);
    const awaiter<bool> holding{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        holding.set(instance->holding());
    });

    BC_REQUIRE(!holding.get());
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__hold__fits_minimum__completes_held_and_written_with_next, acceptor_fixture)
{
    static const system::data_array<2> first{ 'a', 'b' };
    static const system::data_array<2> second{ 'c', 'd' };
    auto params = clear;
    params.minimum_buffer = 64;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const awaiter<bool> held{};
    const awaiter<bool> written{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        instance->hold(true);
        instance->tcp_write({ first.data(), first.size() }, [=](const code& ec, size_t size) NOEXCEPT
        {
            held.set(!ec && size == first.size() && instance->holding());
            instance->hold(false);
            instance->tcp_write({ second.data(), second.size() }, [=](const code& ec, size_t size) NOEXCEPT
            {
                written.set(!ec && size == second.size() && !instance->holding());
            });
        });
        instance->settle();
    });

    BC_REQUIRE(held.get());
    BC_REQUIRE(written.get());

    code ec{};
    system::data_array<4> received{};
    const system::data_array<4> expected{ 'a', 'b', 'c', 'd' };
    io::read(client, io::buffer(received), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(received == expected);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__settle__held__completes_on_settle, acceptor_fixture)
{
    static const system::data_array<2> data{ 'a', 'b' };
    auto params = clear;
    params.minimum_buffer = 64;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const awaiter<bool> settled{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        const auto completed = std::make_shared<bool>(false);
        instance->hold(true);
        instance->tcp_write({ data.data(), data.size() }, [=](const code& ec, size_t size) NOEXCEPT
        {
            *completed = !ec && size == data.size();
        });

        const auto before = *completed;
        instance->settle();
        settled.set(!before && *completed && instance->holding());
    });

    BC_REQUIRE(settled.get());
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__hold__exceeds_minimum__written, acceptor_fixture)
{
    static const system::data_array<2> data{ 'a', 'b' };
    auto params = clear;
    params.minimum_buffer = 1;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const awaiter<bool> written{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        instance->hold(true);
        instance->tcp_write({ data.data(), data.size() }, [=](const code& ec, size_t size) NOEXCEPT
        {
            written.set(!ec && size == data.size() && !instance->holding());
        });
        instance->settle();
    });

    BC_REQUIRE(written.get());

    code ec{};
    system::data_array<2> received{};
    io::read(client, io::buffer(received), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(received == data);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__hold__full_buffer__held_sent_before_serialized, acceptor_fixture)
{
    static const std::string data(64, 'a');
    auto params = clear;
    params.minimum_buffer = 64;
    params.maximum_buffer = 64;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    json::body<>::value_type content{};
    content.model = system::json::object{ { "key", "value" } };
    const auto expected = system::json::serialize(content.model);
    const auto response = std::make_shared<http::response>();
    response->result(http::status::ok);
    response->body() = std::move(content);
    response->prepare_payload();

    const awaiter<bool> held{};
    const awaiter<code> written{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        instance->hold(true);
        instance->tcp_write({ data.data(), data.size() }, [=](const code& ec, size_t size) NOEXCEPT
        {
            held.set(!ec && size == data.size() && instance->holding());
            instance->hold(false);
            instance->http_write(std::move(*response), false, [=](const code& ec, size_t) NOEXCEPT
            {
                written.set(ec);
            });
        });
        instance->settle();
    });

    BC_REQUIRE(held.get());
    BC_REQUIRE_EQUAL(written.get(), error::success);

    code ec{};
    std::string prefix(data.size(), '\0');
    io::read(client, io::buffer(prefix), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(prefix, data);

    http::flat_buffer read_buffer{};
    http::message<false, http::string_body> received{};
    http::read(client, read_buffer, received, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(received.body(), expected);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__release__held__written, acceptor_fixture)
{
    static const system::data_array<2> data{ 'a', 'b' };
    auto params = clear;
    params.minimum_buffer = 64;
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const awaiter<bool> held{};
    const awaiter<bool> released{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        instance->hold(true);
        instance->tcp_write({ data.data(), data.size() }, [=](const code& ec, size_t) NOEXCEPT
        {
            held.set(!ec && instance->holding());
            instance->release([=](const code& ec, size_t size) NOEXCEPT
            {
                released.set(!ec && is_zero(size) && !instance->holding());
            });
        });
        instance->settle();
    });

    BC_REQUIRE(held.get());
    BC_REQUIRE(released.get());

    code ec{};
    system::data_array<2> received{};
    io::read(client, io::buffer(received), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(received == data);
    instance->stop();
}

BC_FIXTURE_TEST_CASE(socket__lazy_stop__held__written, acceptor_fixture)
{
    static const system::data_array<2> data{ 'a', 'b' };
    auto params = clear;
    params.minimum_buffer = 64;
    params.connect_timeout = std::chrono::seconds(10);
    const awaiter<code> accepted{};
    const auto instance = accept(params, accepted);
    BC_REQUIRE_EQUAL(accepted.get(), error::success);

    const awaiter<bool> held{};
    io::post(instance->strand(), [=]() NOEXCEPT
    {
        instance->hold(true);
        instance->tcp_write({ data.data(), data.size() }, [=](const code& ec, size_t) NOEXCEPT
        {
            held.set(!ec && instance->holding());
            instance->lazy_stop();
        });
        instance->settle();
    });

    BC_REQUIRE(held.get());

    code ec{};
    system::data_array<2> received{};
    io::read(client, io::buffer(received), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(received == data);
    instance->stop();
}

BC_AUTO_TEST_SUITE_END()
