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

BC_AUTO_TEST_SUITE(session_server_tests)

using namespace bc::system::chain;

static const settings::secure_server server_options{ "test" };

class mock_channel
  : public channel
{
public:
    mock_channel(const logger& log, const socket::ptr& socket,
        uint64_t identifier, const settings_t& settings,
        const options_t& options) NOEXCEPT
      : channel(log, socket, identifier, settings, options)
    {
    }

    void resume() NOEXCEPT override
    {
        resumed_ = true;
    }

    bool resumed() const NOEXCEPT
    {
        return resumed_;
    }

private:
    std::atomic_bool resumed_{ false };
};

class mock_session
  : public session_server
{
public:
    mock_session(net& network, uint64_t identifier) NOEXCEPT
      : session_server(network, identifier, server_options, {})
    {
    }

    using session::start_channel;
    using session::defer;
    using session::create_service;
    using session::create_acceptor_sam;
    using session::stopped;

    void start_base(result_handler&& handler) NOEXCEPT
    {
        session::start(std::move(handler));
    }

    void attach_protocols(const channel::ptr&) NOEXCEPT override
    {
        protocoled_ = true;
    }

    channel::ptr create_channel(const socket::ptr&) NOEXCEPT override
    {
        return {};
    }

    bool attached_protocols() const NOEXCEPT
    {
        return protocoled_;
    }

private:
    std::atomic_bool protocoled_{ false };
};

class mock_session_handshake_fail
  : public mock_session
{
public:
    using mock_session::mock_session;

    void do_attach_handshake(const channel::ptr&,
        const result_handler& handshake) NOEXCEPT override
    {
        handshake(error::invalid_magic);
    }
};

template <class Session>
static void start(net& instance, const std::shared_ptr<Session>& session)
{
    std::promise<code> started;
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->start_base([&](const code& ec) NOEXCEPT
        {
            started.set_value(ec);
        });
    });

    BC_REQUIRE_EQUAL(started.get_future().get(), error::success);
}

template <class Session>
static void stop(net& instance, const std::shared_ptr<Session>& session)
{
    std::promise<bool> stopped;
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->stop();
        stopped.set_value(true);
    });

    BC_REQUIRE(stopped.get_future().get());
}

static std::shared_ptr<mock_channel> make_channel(net& instance)
{
    socket::parameters params
    {
        .maximum_request = 42,
        .maximum_buffer = server_options.maximum_buffer
    };
    const auto socket = std::make_shared<network::socket>(instance.log,
        instance.service(), std::move(params));
    return std::make_shared<mock_channel>(instance.log, socket, 42,
        instance.network_settings(), server_options);
}

BC_AUTO_TEST_CASE(session_server__identifier__constructed__expected)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_session>(instance, 42);
    BC_REQUIRE_EQUAL(session->identifier(), 42u);
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__start__disabled__success_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_session>(instance, 1);

    std::promise<code> started;
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->start([&](const code& ec) NOEXCEPT
        {
            started.set_value(ec);
        });
    });

    BC_REQUIRE_EQUAL(started.get_future().get(), error::success);
    BC_REQUIRE(session->stopped());
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__create_service__always__acceptor)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_session>(instance, 1);
    BC_REQUIRE(session->create_service({ .maximum_request = 42, .maximum_buffer = server_options.maximum_buffer }));
    BC_REQUIRE(session->create_acceptor_sam());
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__defer__stopped__service_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_session>(instance, 1);

    std::promise<code> deferred;
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->defer([&](const code& ec) NOEXCEPT
        {
            deferred.set_value(ec);
        });
    });

    BC_REQUIRE_EQUAL(deferred.get_future().get(), error::service_stopped);
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__start_channel__started__protocols_attached_stopped_by_session)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_session>(instance, 1);
    start(instance, session);

    const auto channel = make_channel(instance);
    std::promise<code> started_channel;
    std::promise<code> stopped_channel;
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->start_channel(channel,
            [&](const code& ec) NOEXCEPT
            {
                started_channel.set_value(ec);
            },
            [&](const code& ec) NOEXCEPT
            {
                stopped_channel.set_value(ec);
            });
    });

    BC_REQUIRE_EQUAL(started_channel.get_future().get(), error::success);
    BC_REQUIRE(session->attached_protocols());
    BC_REQUIRE(channel->resumed());
    BC_REQUIRE(!channel->stopped());

    stop(instance, session);
    BC_REQUIRE_EQUAL(stopped_channel.get_future().get(), error::service_stopped);
    BC_REQUIRE(channel->stopped());
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__start_channel__handshake_failure__handlers_failure_channel_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_session_handshake_fail>(instance, 1);
    start(instance, session);

    const auto channel = make_channel(instance);
    std::promise<code> started_channel;
    std::promise<code> stopped_channel;
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->start_channel(channel,
            [&](const code& ec) NOEXCEPT
            {
                started_channel.set_value(ec);
            },
            [&](const code& ec) NOEXCEPT
            {
                stopped_channel.set_value(ec);
            });
    });

    BC_REQUIRE_EQUAL(started_channel.get_future().get(), error::invalid_magic);
    BC_REQUIRE_EQUAL(stopped_channel.get_future().get(), error::invalid_magic);
    BC_REQUIRE(!session->attached_protocols());
    BC_REQUIRE(channel->stopped());

    stop(instance, session);
    instance.close();
}

// Accept cycle (the test connects as a raw client on loopback).
// ============================================================================

static settings::secure_server enabled_options()
{
    settings::secure_server options{ "test" };
    options.connections = 1;
    options.binds.emplace_back("127.0.0.1");
    return options;
}

static const auto one_connection = enabled_options();

static settings::secure_server address_limited_options()
{
    auto options = enabled_options();
    options.connections = 2;
    options.address_connections = 1;
    return options;
}

static const auto one_per_address = address_limited_options();

class mock_server
  : public session_server
{
public:
    mock_server(net& network, uint64_t identifier, const options_t& options) NOEXCEPT
      : session_server(network, identifier, options, {}), options_(options)
    {
    }

    void attach_protocols(const channel::ptr& channel) NOEXCEPT override
    {
        if (protocoled_.exchange(true))
            return;

        // Queued behind the channel start handler.
        io::post(channel->strand(), [this]() NOEXCEPT
        {
            io::post(strand(), [this]() NOEXCEPT
            {
                attached_.set_value(true);
            });
        });
    }

    channel::ptr create_channel(const socket::ptr& socket) NOEXCEPT override
    {
        return std::make_shared<mock_channel>(log, socket, create_key(),
            network_settings(), options_);
    }

    acceptor::ptr create_service(socket::parameters&& params) NOEXCEPT override
    {
        acceptor_ = session_server::create_service(std::move(params));
        return acceptor_;
    }

    bool require_attached() NOEXCEPT
    {
        return attached_.get_future().get();
    }

    uint16_t port() NOEXCEPT
    {
        std::promise<uint16_t> bound{};
        io::post(strand(), [&]() NOEXCEPT
        {
            bound.set_value(acceptor_->local().port());
        });

        return bound.get_future().get();
    }

private:
    const options_t& options_;
    acceptor::ptr acceptor_{};
    std::atomic_bool protocoled_{ false };
    std::promise<bool> attached_{};
};

class mock_server_disabled
  : public mock_server
{
public:
    using mock_server::mock_server;

    bool enabled() const NOEXCEPT override
    {
        return false;
    }
};

class mock_server_pending
  : public mock_server
{
public:
    using mock_server::mock_server;

    void do_attach_handshake(const channel::ptr&,
        const result_handler&) NOEXCEPT override
    {
    }
};

template <class Session>
static code start_server(net& instance, const std::shared_ptr<Session>& session)
{
    std::promise<code> started;
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->start([&](const code& ec) NOEXCEPT
        {
            started.set_value(ec);
        });
    });

    return started.get_future().get();
}

// Read until the server disconnects, returning true if dropped.
static bool dropped(io::socket& client)
{
    code ec{};
    uint8_t byte{};
    io::read(client, io::buffer(&byte, one), ec);
    return ec == error::peer_disconnect || ec == error::peer_disconnect;
}

BC_AUTO_TEST_CASE(session_server__accept__client__protocols_attached)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_server>(instance, 1, one_connection);
    BC_REQUIRE_EQUAL(start_server(instance, session), error::success);

    io::context io{};
    io::socket client{ io };
    REQUIRE_SUCCESS(client, connect, test::loopback(session->port()));
    BC_REQUIRE(session->require_attached());

    stop(instance, session);
    BC_REQUIRE(dropped(client));
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__accept__oversubscribed__second_client_dropped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_server>(instance, 1, one_connection);
    BC_REQUIRE_EQUAL(start_server(instance, session), error::success);

    io::context io{};
    io::socket first{ io };
    REQUIRE_SUCCESS(first, connect, test::loopback(session->port()));
    BC_REQUIRE(session->require_attached());

    io::socket second{ io };
    REQUIRE_SUCCESS(second, connect, test::loopback(session->port()));
    BC_REQUIRE(dropped(second));

    stop(instance, session);
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__accept__pending_handshake__second_client_dropped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_server_pending>(instance, 1, one_connection);
    BC_REQUIRE_EQUAL(start_server(instance, session), error::success);

    io::context io{};
    io::socket first{ io };
    REQUIRE_SUCCESS(first, connect, test::loopback(session->port()));

    io::socket second{ io };
    REQUIRE_SUCCESS(second, connect, test::loopback(session->port()));
    BC_REQUIRE(dropped(second));

    stop(instance, session);
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__accept__address_limit__second_client_dropped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_server>(instance, 1, one_per_address);
    BC_REQUIRE_EQUAL(start_server(instance, session), error::success);

    io::context io{};
    io::socket first{ io };
    REQUIRE_SUCCESS(first, connect, test::loopback(session->port()));
    BC_REQUIRE(session->require_attached());

    io::socket second{ io };
    REQUIRE_SUCCESS(second, connect, test::loopback(session->port()));
    BC_REQUIRE(dropped(second));

    stop(instance, session);
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__accept__disabled__client_dropped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const auto session = std::make_shared<mock_server_disabled>(instance, 1, one_connection);
    BC_REQUIRE_EQUAL(start_server(instance, session), error::success);

    io::context io{};
    io::socket client{ io };
    REQUIRE_SUCCESS(client, connect, test::loopback(session->port()));
    BC_REQUIRE(dropped(client));

    stop(instance, session);
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__accept__blacklisted__client_dropped)
{
    const logger log{};
    settings set(test::network_settings());
    set.blacklists.emplace_back("127.0.0.1");
    net instance(set, log);
    const auto session = std::make_shared<mock_server>(instance, 1, one_connection);
    BC_REQUIRE_EQUAL(start_server(instance, session), error::success);

    io::context io{};
    io::socket client{ io };
    REQUIRE_SUCCESS(client, connect, test::loopback(session->port()));
    BC_REQUIRE(dropped(client));

    stop(instance, session);
    instance.close();
}

BC_AUTO_TEST_CASE(session_server__accept__not_whitelisted__client_dropped)
{
    const logger log{};
    settings set(test::network_settings());
    set.whitelists.emplace_back("1.2.3.4");
    net instance(set, log);
    const auto session = std::make_shared<mock_server>(instance, 1, one_connection);
    BC_REQUIRE_EQUAL(start_server(instance, session), error::success);

    io::context io{};
    io::socket client{ io };
    REQUIRE_SUCCESS(client, connect, test::loopback(session->port()));
    BC_REQUIRE(dropped(client));

    stop(instance, session);
    instance.close();
}

BC_AUTO_TEST_SUITE_END()
