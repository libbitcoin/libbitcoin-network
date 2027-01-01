/**
 * Copyright (c) 2011-2027 libbitcoin developers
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
#include "test.hpp"

#include <cstdio>
#include <future>

struct net_tests_setup_fixture
{
    net_tests_setup_fixture()
    {
        test::remove(TEST_NAME);
    }

    ~net_tests_setup_fixture()
    {
        test::remove(TEST_NAME);
    }
};

BC_FIXTURE_TEST_SUITE(net_tests, net_tests_setup_fixture)

using namespace bc::system::chain;
using namespace network::messages::peer;

template <error::error_t ManualCode = error::success,
    error::error_t SeedCode = error::success>
class mock_net_session_start
  : public net
{
public:
    mock_net_session_start(const settings& settings, const logger& log,
        const code& hosts_start=error::success) NOEXCEPT
      : net(settings, log), hosts_start_(hosts_start)
    {
    }

    code start_hosts() NOEXCEPT override
    {
        return hosts_start_;
    }

    session_manual::ptr attach_manual_session() NOEXCEPT override
    {
        return attach<mock_session_manual>(*this);
    }

    session_seed::ptr attach_seed_session() NOEXCEPT override
    {
        return attach<mock_session_seed>(*this);
    }

private:
    const code hosts_start_;

    class mock_session_manual
      : public session_manual
    {
    public:
        using session_manual::session_manual;

        void start(result_handler&& handler) NOEXCEPT override
        {
            handler(ManualCode);
        }
    };

    class mock_session_seed
      : public session_seed
    {
    public:
        using session_seed::session_seed;

        void start(result_handler&& handler) NOEXCEPT override
        {
            handler(SeedCode);
        }
    };
};

template <error::error_t InboundCode = error::success,
    error::error_t OutboundCode = error::success>
class mock_net_session_run
  : public net
{
public:
    mock_net_session_run(const settings& settings, const logger& log,
        bool started) NOEXCEPT
      : net(settings, log), closed_(!started)
    {
    }

    bool closed() const NOEXCEPT override
    {
        return closed_;
    }

    session_inbound::ptr attach_inbound_session() NOEXCEPT override
    {
        return attach<mock_session_inbound>(*this);
    }

    session_outbound::ptr attach_outbound_session() NOEXCEPT override
    {
        return attach<mock_session_outbound>(*this);
    }

private:
    const bool closed_;

    class mock_session_inbound
      : public session_inbound
    {
    public:
        using session_inbound::session_inbound;

        void start(result_handler&& handler) NOEXCEPT override
        {
            handler(InboundCode);
        }
    };

    class mock_session_outbound
      : public session_outbound
    {
    public:
        using session_outbound::session_outbound;

        void start(result_handler&& handler) NOEXCEPT override
        {
            handler(OutboundCode);
        }
    };
};

BC_AUTO_TEST_CASE(net__network_settings__unstarted__expected)
{
    const logger log{};
    settings set(test::network_settings());
    BC_REQUIRE_EQUAL(set.threads, 0u);

    net net(set, log);
    BC_REQUIRE_EQUAL(net.network_settings().threads, 0u);
}

BC_AUTO_TEST_CASE(net__address_count__unstarted__zero)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    BC_REQUIRE_EQUAL(net.address_count(), 0u);
}

BC_AUTO_TEST_CASE(net__address_counts__unstarted__zeros)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    BC_REQUIRE(net.address_counts() == config::address_counts{});
}

BC_AUTO_TEST_CASE(net__dump_addresses__unstarted__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    std::promise<std::pair<code, address_cptr>> promise{};
    net.dump_addresses([&](const code& ec, const address_cptr& message) NOEXCEPT
    {
        promise.set_value({ ec, message });
    });

    const auto result = promise.get_future().get();
    BC_REQUIRE_EQUAL(result.first, error::service_stopped);
    BC_REQUIRE(!result.second);
}

BC_AUTO_TEST_CASE(net__channel_count__unstarted__zero)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    BC_REQUIRE_EQUAL(net.channel_count(), 0u);
}

BC_AUTO_TEST_CASE(net__connect__unstarted__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    std::promise<std::pair<code, channel::ptr>> promise{};
    const auto handler = [&](const code& ec, const channel::ptr& channel) NOEXCEPT
    {
        promise.set_value({ ec, channel });
        return true;
    };

    net.connect({ "truckers.ca" });
    net.connect({ "truckers.ca", 42 });
    net.connect({ "truckers.ca", 42 }, handler);
    const auto result = promise.get_future().get();
    BC_REQUIRE_EQUAL(result.first, error::service_stopped);
    BC_REQUIRE(!result.second);
}

BC_AUTO_TEST_CASE(net__subscribe_connect__closed___service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    net.close();

    std::promise<std::pair<code, channel::ptr>> promise_handler{};
    const auto handler = [&](const code& ec, const channel::ptr& channel) NOEXCEPT
    {
        promise_handler.set_value({ ec, channel });
        return false;
    };

    std::promise<std::pair<code, net::object_key>> promise_complete{};
    const auto complete = [&](const code& ec, net::object_key key) NOEXCEPT
    {
        // First key is ++0;
        promise_complete.set_value({ ec, key });
    };

    net.subscribe_connect(handler, complete);
    const auto result1 = promise_complete.get_future().get();
    BC_REQUIRE_EQUAL(result1.first, error::service_stopped);
    BC_REQUIRE_EQUAL(result1.second, zero);

    const auto result2 = promise_handler.get_future().get();
    BC_REQUIRE_EQUAL(result2.first, error::service_stopped);
    BC_REQUIRE(!result2.second);
}

BC_AUTO_TEST_CASE(net__subscribe_connect__unclosed___success)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    std::promise<std::pair<code, channel::ptr>> promise_handler{};
    const auto handler = [&](const code& ec, const channel::ptr& channel) NOEXCEPT
    {
        promise_handler.set_value({ ec, channel });
        return false;
    };

    std::promise<std::pair<code, net::object_key>> promise_complete{};
    const auto complete = [&](const code& ec, net::object_key key) NOEXCEPT
    {
        // First key is ++0;
        promise_complete.set_value({ ec, key });
    };

    net.subscribe_connect(handler, complete);
    const auto result1 = promise_complete.get_future().get();
    BC_REQUIRE_EQUAL(result1.first, error::success);
    BC_REQUIRE_EQUAL(result1.second, one);

    // Close (or ~net) required to clear subscription.
    net.close();
    const auto result2 = promise_handler.get_future().get();
    BC_REQUIRE_EQUAL(result2.first, error::service_stopped);
    BC_REQUIRE(!result2.second);
}

BC_AUTO_TEST_CASE(net__subscribe_close__closed__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    net.close();

    std::promise<code> promise_handler;
    const auto handler = [&](const code& ec) NOEXCEPT
    {
        promise_handler.set_value(ec);
        return true;
    };

    std::promise<std::pair<code, net::object_key>> promise_complete;
    const auto complete = [&](const code& ec, net::object_key key) NOEXCEPT
    {
        // First key is ++0;
        promise_complete.set_value({ ec, key });
    };

    net.subscribe_close(handler, complete);
    const auto result = promise_complete.get_future().get();
    BC_REQUIRE_EQUAL(result.first, error::service_stopped);
    BC_REQUIRE_EQUAL(result.second, zero);
    BC_REQUIRE_EQUAL(promise_handler.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__subscribe_close__unclosed___success)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    std::promise<code> promise_handler;
    const auto handler = [&](const code& ec) NOEXCEPT
    {
        promise_handler.set_value(ec);
        return true;
    };

    std::promise<std::pair<code, net::object_key>> promise_complete;
    const auto complete = [&](const code& ec, net::object_key key) NOEXCEPT
    {
        // First key is ++0;
        promise_complete.set_value({ ec, key });
    };

    net.subscribe_close(handler, complete);
    const auto result = promise_complete.get_future().get();
    BC_REQUIRE_EQUAL(result.first, error::success);
    BC_REQUIRE_EQUAL(result.second, one);

    // Close (or ~net) required to clear subscription.
    net.close();
    BC_REQUIRE_EQUAL(promise_handler.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__start__outbound_connections_but_no_peers_no_seeds__seeding_unsuccessful)
{
    const logger log{};
    settings set(test::network_settings());
    set.outbound.seeds.clear();
    BC_REQUIRE(set.manual.peers.empty());

    net net(set, log);
    BC_REQUIRE(net.network_settings().manual.peers.empty());
    BC_REQUIRE(net.network_settings().outbound.seeds.empty());

    std::promise<code> promise;
    const auto handler = [&](const code& ec) NOEXCEPT
    {
        promise.set_value(ec);
    };

    net.start(handler);
    BC_REQUIRE_EQUAL(promise.get_future().get(), error::seeding_unsuccessful);
}

BC_AUTO_TEST_CASE(net__run__closed__service_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    net net(set, log);
    net.close();

    std::promise<code> promise;
    const auto handler = [&](const code& ec) NOEXCEPT
    {
        promise.set_value(ec);
    };

    net.run(handler);
    BC_REQUIRE_EQUAL(promise.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__run__started_no_outbound_connections__success)
{
    const logger log{};
    settings set(test::network_settings());
    set.outbound.connections = 0;
    set.outbound.seeds.clear();
    BC_REQUIRE(set.manual.peers.empty());

    net net(set, log);
    BC_REQUIRE(net.network_settings().manual.peers.empty());
    BC_REQUIRE(net.network_settings().outbound.seeds.empty());

    std::promise<code> promise_run;
    const auto run_handler = [&](const code& ec) NOEXCEPT
    {
        promise_run.set_value(ec);
    };

    std::promise<code> promise_start;
    const auto start_handler = [&](const code& ec) NOEXCEPT
    {
        promise_start.set_value(ec);
        net.run(run_handler);
    };

    net.start(start_handler);
    BC_REQUIRE_EQUAL(promise_start.get_future().get(), error::success);
    BC_REQUIRE_EQUAL(promise_run.get_future().get(), error::success);
}

class mock_settings final
  : public settings
{
public:
    mock_settings(const settings& base) NOEXCEPT
      : settings(base)
    {
    }

    // Override derivative name, using directory as file.
    std::filesystem::path hosts_file() const NOEXCEPT override
    {
        return path;
    }
};

BC_AUTO_TEST_CASE(net__run__started_no_peers_no_seeds_one_connection_one_batch__success)
{
    const logger log{};
    mock_settings set(test::network_settings());
    BC_REQUIRE(set.manual.peers.empty());

    // This implies seeding would be required.
    set.outbound.host_pool_capacity = 1;

    // There are no seeds, so seeding would fail.
    set.outbound.seeds.clear();

    // Cache one address to preclude seeding.
    set.path = TEST_NAME;
    system::ofstream file(set.hosts_file());
    file << config::authority{ "1.2.3.4:42" } << std::endl;

    // Configure one connection with one batch.
    set.outbound.connect_batch_size = 1;
    set.outbound.connections = 1;

    net net(set, log);

    std::promise<code> promise_run;
    const auto run_handler = [&](const code& ec) NOEXCEPT
    {
        promise_run.set_value(ec);
    };

    std::promise<code> promise_start;
    const auto start_handler = [&](const code& ec) NOEXCEPT
    {
        promise_start.set_value(ec);
        net.run(run_handler);
    };

    net.start(start_handler);
    BC_REQUIRE_EQUAL(promise_start.get_future().get(), error::success);
    BC_REQUIRE_EQUAL(promise_run.get_future().get(), error::success);
}

// start

BC_AUTO_TEST_CASE(net__start__success_success__success)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::success, error::success> net(set, log);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::success);
}

BC_AUTO_TEST_CASE(net__start__unknown_success__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::unknown, error::success> net(set, log);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::unknown);
}

BC_AUTO_TEST_CASE(net__start__success_unknown__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::success, error::unknown> net(set, log);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::unknown);
}

BC_AUTO_TEST_CASE(net__start__unknown_unknown__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::unknown, error::unknown> net(set, log);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::unknown);
}

BC_AUTO_TEST_CASE(net__start__file_load_success_success__file_load)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::success, error::success> net(set, log, error::file_load);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::file_load);
}

BC_AUTO_TEST_CASE(net__start__file_load_unknown_success__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::unknown, error::success> net(set, log, error::file_load);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::unknown);
}

BC_AUTO_TEST_CASE(net__start__file_load_success_unknown__file_load)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::success, error::unknown> net(set, log, error::file_load);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::file_load);
}

BC_AUTO_TEST_CASE(net__start__file_load_unknown_unknown__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_start<error::unknown, error::unknown> net(set, log, error::file_load);

    std::promise<code> start;
    std::promise<code> run;
    net.start([&](const code& ec) NOEXCEPT
    {
        start.set_value(ec);
    });

    BC_REQUIRE_EQUAL(start.get_future().get(), error::unknown);
}

// run

BC_AUTO_TEST_CASE(net__run__stopped_success_success__service_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::success, error::success> net(set, log, false);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__run__started_success_success__success)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::success, error::success> net(set, log, true);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::success);
}

BC_AUTO_TEST_CASE(net__run__stopped_unknown_success__service_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::unknown, error::success> net(set, log, false);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__run__started_unknown_success__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::unknown, error::success> net(set, log, true);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::unknown);
}

BC_AUTO_TEST_CASE(net__run__stopped_success_unknown__service_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::success, error::unknown> net(set, log, false);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__run__started_success_unknown__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::success, error::unknown> net(set, log, true);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::unknown);
}

BC_AUTO_TEST_CASE(net__run__stopped_unknown_unknown__service_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::unknown, error::unknown> net(set, log, false);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__run__started_unknown_unknown__unknown)
{
    const logger log{};
    settings set(test::network_settings());
    mock_net_session_run<error::unknown, error::unknown> net(set, log, true);

    std::promise<code> run;
    net.run([&](const code& ec) NOEXCEPT
    {
        run.set_value(ec);
    });

    BC_REQUIRE_EQUAL(run.get_future().get(), error::unknown);
}

// protected

class net_accessor
  : public net
{
public:
    using net::net;
    using net::create_service;
    using net::create_acceptor_sam;
    using net::to_connector;
    using net::fetch;
    using net::save;
    using net::store_nonce;
    using net::unstore_nonce;
    using net::count_channel;
    using net::uncount_channel;

    void subscribe_close_stranded(stop_handler&& handler) NOEXCEPT
    {
        net::subscribe_close(std::move(handler));
    }

    template <class Session>
    typename Session::ptr attach_service_stranded() NOEXCEPT
    {
        return net::attach_service<Session>(*this);
    }

    template <class Session>
    typename Session::ptr attach_stranded() NOEXCEPT
    {
        return net::attach<Session>(*this);
    }
};

class mock_service_session
  : public session_manual
{
public:
    typedef std::shared_ptr<mock_service_session> ptr;
    using session_manual::session_manual;
    using session_manual::stopped;
    using session_manual::unsubscribe_close;

    void stop() NOEXCEPT override
    {
        ++stops;
        session_manual::stop();
    }

    size_t stops{};
};

class closed_net_accessor
  : public net_accessor
{
public:
    using net_accessor::net_accessor;
    using net::do_run;

    bool closed() const NOEXCEPT override
    {
        return true;
    }
};

template <typename Function>
static auto on_strand(net& instance, Function&& function)
{
    std::promise<decltype(function())> promise{};
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        promise.set_value(function());
    });

    return promise.get_future().get();
}

static const settings::tcp_server peer_options{ "test" };

static channel_peer::ptr make_inbound(net& instance, const logger& log)
{
    const network::socket::parameters params
    {
        .maximum_request = 42,
        .maximum_buffer = peer_options.maximum_buffer
    };

    const auto socket = std::make_shared<network::socket>(log,
        instance.service(), params);
    return std::make_shared<channel_peer>(log, socket, 1,
        instance.network_settings(), peer_options);
}

static channel_peer::ptr make_outbound(net& instance, const logger& log)
{
    const network::socket::parameters params
    {
        .maximum_request = 42,
        .maximum_buffer = peer_options.maximum_buffer
    };

    const config::endpoint endpoint{ "1.2.3.4", 42 };
    const auto socket = std::make_shared<network::socket>(log,
        instance.service(), params, config::address{}, endpoint, false);
    return std::make_shared<channel_peer>(log, socket, 2,
        instance.network_settings(), peer_options);
}

BC_AUTO_TEST_CASE(net__suspend__resume__expected)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    BC_REQUIRE(!net.suspended());

    net.suspend(error::unknown);
    BC_REQUIRE(net.suspended());

    BC_REQUIRE(net.resume());
    BC_REQUIRE(!net.suspended());
}

BC_AUTO_TEST_CASE(net__reserved_count__unstarted__zero)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    BC_REQUIRE_EQUAL(net.reserved_count(), 0u);
}

BC_AUTO_TEST_CASE(net__fetch_totals__unstarted__success_empty)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    std::promise<std::pair<code, net::totals>> promise{};
    net.fetch_totals([&](const code& ec, const net::totals::cptr& totals) NOEXCEPT
    {
        promise.set_value({ ec, *totals });
    });

    const auto result = promise.get_future().get();
    BC_REQUIRE_EQUAL(result.first, error::success);
    BC_REQUIRE_EQUAL(result.second.sent, 0u);
    BC_REQUIRE_EQUAL(result.second.received, 0u);
    BC_REQUIRE(result.second.actives.empty());
}

BC_AUTO_TEST_CASE(net__fetch_totals__closed__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    net.close();

    std::promise<code> promise{};
    net.fetch_totals([&](const code& ec, const net::totals::cptr&) NOEXCEPT
    {
        promise.set_value(ec);
    });

    BC_REQUIRE_EQUAL(promise.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__unsubscribe_connect__subscribed__desubscribed)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    std::promise<code> promise_handler{};
    const auto handler = [&](const code& ec, const channel::ptr&) NOEXCEPT
    {
        promise_handler.set_value(ec);
        return false;
    };

    std::promise<net::object_key> promise_complete{};
    const auto complete = [&](const code&, net::object_key key) NOEXCEPT
    {
        promise_complete.set_value(key);
    };

    net.subscribe_connect(handler, complete);
    const auto key = promise_complete.get_future().get();
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.connect_subscriber_count(); }), 1u);

    net.unsubscribe_connect(key);
    BC_REQUIRE_EQUAL(promise_handler.get_future().get(), error::desubscribed);
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.connect_subscriber_count(); }), 0u);
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.stop_subscriber_count(); }), 0u);
}

BC_AUTO_TEST_CASE(net__create_service__always__acceptor)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    BC_REQUIRE(net.create_service({ .maximum_request = 42 }));
}

BC_AUTO_TEST_CASE(net__create_acceptor_sam__privacy__acceptor_sam)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log, service::node_none, service::node_encrypted_transport);
    BC_REQUIRE(net.create_acceptor_sam());
}

BC_AUTO_TEST_CASE(net__to_connector__proxied_privacy__connector_socks)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log, service::node_none, service::node_encrypted_transport);
    settings::socks5 socks{};
    socks.socks = { "127.0.0.1:65140" };
    const auto instance = net.to_connector(socks, set.outbound, seconds(1), 0);
    BC_REQUIRE(std::dynamic_pointer_cast<connector_socks>(instance));
}

BC_AUTO_TEST_CASE(net__to_connector__unproxied__connector)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    const auto instance = net.to_connector(settings::socks5{}, set.outbound, seconds(1), 0);
    BC_REQUIRE(instance);
    BC_REQUIRE(!std::dynamic_pointer_cast<connector_socks>(instance));
}

BC_AUTO_TEST_CASE(net__save__unstarted__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);

    std::promise<code> promise{};
    net.save(system::to_shared(address{}), [&](const code& ec, size_t) NOEXCEPT
    {
        promise.set_value(ec);
    });

    BC_REQUIRE_EQUAL(promise.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__save__closed__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    closed_net_accessor net(set, log);

    std::promise<code> promise{};
    net.save(system::to_shared(address{}), [&](const code& ec, size_t) NOEXCEPT
    {
        promise.set_value(ec);
    });

    BC_REQUIRE_EQUAL(promise.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__fetch__closed__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    closed_net_accessor net(set, log);

    std::promise<code> promise{};
    net.fetch([&](const code& ec, const address_cptr&) NOEXCEPT
    {
        promise.set_value(ec);
    });

    BC_REQUIRE_EQUAL(promise.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__do_run__closed__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    closed_net_accessor net(set, log);

    std::promise<code> promise{};
    io::post(net.strand(), [&]() NOEXCEPT
    {
        net.do_run([&](const code& ec) NOEXCEPT
        {
            promise.set_value(ec);
        });
    });

    BC_REQUIRE_EQUAL(promise.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__store_nonce__outbound__stored_once)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    const auto channel = make_outbound(net, log);

    BC_REQUIRE(on_strand(net, [&]() NOEXCEPT { return net.store_nonce(*channel); }));
    BC_REQUIRE(!on_strand(net, [&]() NOEXCEPT { return net.store_nonce(*channel); }));
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.nonces_count(); }), 1u);
    BC_REQUIRE(on_strand(net, [&]() NOEXCEPT { return net.unstore_nonce(*channel); }));
    BC_REQUIRE(!on_strand(net, [&]() NOEXCEPT { return net.unstore_nonce(*channel); }));
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.nonces_count(); }), 0u);
    channel->stop(error::service_stopped);
}

BC_AUTO_TEST_CASE(net__count_channel__outbound_duplicate__address_in_use)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    const auto channel = make_outbound(net, log);

    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.count_channel(*channel); }), error::success);
    BC_REQUIRE_EQUAL(net.channel_count(), 1u);
    BC_REQUIRE_EQUAL(net.reserved_count(), 1u);
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.count_channel(*channel); }), error::address_in_use);
    BC_REQUIRE_EQUAL(net.channel_count(), 1u);

    on_strand(net, [&]() NOEXCEPT { net.uncount_channel(*channel); return true; });
    BC_REQUIRE_EQUAL(net.channel_count(), 0u);
    BC_REQUIRE_EQUAL(net.reserved_count(), 0u);
    channel->stop(error::service_stopped);
}

BC_AUTO_TEST_CASE(net__count_channel__inbound_own_nonce__accept_failed)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    const auto outbound = make_outbound(net, log);
    const auto inbound = make_inbound(net, log);

    const auto version = std::make_shared<messages::peer::version>();
    version->nonce = outbound->nonce();
    std::promise<bool> promise{};
    io::post(inbound->strand(), [&]() NOEXCEPT
    {
        inbound->set_peer_version(version);
        promise.set_value(true);
    });

    BC_REQUIRE(promise.get_future().get());
    BC_REQUIRE(on_strand(net, [&]() NOEXCEPT { return net.store_nonce(*outbound); }));
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.count_channel(*inbound); }), error::accept_failed);
    BC_REQUIRE_EQUAL(net.inbound_channel_count(), 0u);
    outbound->stop(error::service_stopped);
    inbound->stop(error::service_stopped);
}

BC_AUTO_TEST_CASE(net__connect_handled__closed__service_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    net.close();

    code result{};
    net.connect({ "truckers.ca", 42 }, [&](const code& ec, const channel::ptr&) NOEXCEPT
    {
        result = ec;
        return false;
    });

    BC_REQUIRE_EQUAL(result, error::service_stopped);
}

BC_AUTO_TEST_CASE(net__stop_services__attached_service__stopped_once)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);

    const auto session = on_strand(net, [&]() NOEXCEPT { return net.attach_service_stranded<mock_service_session>(); });
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.service_subscriber_count(); }), 1u);
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.stop_subscriber_count(); }), 0u);

    net.stop_services(error::service_stopped);
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.service_subscriber_count(); }), 0u);
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return session->stops; }), 1u);
    net.close();
    BC_REQUIRE_EQUAL(session->stops, 1u);
}

BC_AUTO_TEST_CASE(net__stop_services__attached_session__not_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);

    const auto session = on_strand(net, [&]() NOEXCEPT { return net.attach_stranded<mock_service_session>(); });
    net.stop_services(error::service_stopped);
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return session->stops; }), 0u);
    net.close();
    BC_REQUIRE_EQUAL(session->stops, 1u);
}

BC_AUTO_TEST_CASE(net__stop_services__service_acceptor__not_suspended)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);

    net.stop_services(error::service_stopped);
    const auto acceptor = on_strand(net, [&]() NOEXCEPT { return net.create_service({}); });

    std::promise<code> promise{};
    const auto started = on_strand(net, [&]() NOEXCEPT
    {
        const auto ec = acceptor->start(config::authority{ system::ip::ipv4::loopback(), 0 });
        acceptor->accept([&](const code& ec, const socket::ptr&) NOEXCEPT { promise.set_value(ec); });
        acceptor->stop();
        return ec;
    });

    const auto accepted = promise.get_future().get();
    net.close();
    BC_REQUIRE_EQUAL(started, error::success);
    BC_REQUIRE_EQUAL(accepted, error::operation_canceled);
}

BC_AUTO_TEST_CASE(net__attach_service__services_stopped__started_session_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    net.stop_services(error::service_stopped);

    std::promise<code> promise{};
    const auto session = on_strand(net, [&]() NOEXCEPT
    {
        const auto service = net.attach_service_stranded<mock_service_session>();
        service->start([&](const code& ec) NOEXCEPT { promise.set_value(ec); });
        return service;
    });

    const auto started = promise.get_future().get();
    const auto stopped = on_strand(net, [&]() NOEXCEPT { return session->stopped(); });
    net.close();
    BC_REQUIRE_EQUAL(started, error::success);
    BC_REQUIRE(stopped);
}

BC_AUTO_TEST_CASE(net__unsubscribe_close__attached_service__unsubscribed)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);

    const auto session = on_strand(net, [&]() NOEXCEPT { return net.attach_service_stranded<mock_service_session>(); });
    session->unsubscribe_close();
    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.service_subscriber_count(); }), 0u);
}

BC_AUTO_TEST_CASE(net__subscribe_close__stranded__subscribed_then_stopped)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);

    std::promise<code> promise{};
    on_strand(net, [&]() NOEXCEPT
    {
        net.subscribe_close_stranded([&](const code& ec) NOEXCEPT
        {
            promise.set_value(ec);
            return false;
        });

        return true;
    });

    BC_REQUIRE_EQUAL(on_strand(net, [&]() NOEXCEPT { return net.stop_subscriber_count(); }), 1u);
    net.close();
    BC_REQUIRE_EQUAL(promise.get_future().get(), error::service_stopped);
}

BC_AUTO_TEST_CASE(net__wire_tx_demanded__unstarted__false)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);
    BC_REQUIRE(!net.wire_tx_demanded());
    BC_REQUIRE(!net.wire_block_demanded());
}

BC_AUTO_TEST_CASE(net__demand_wire_tx__demanded_twice_undemanded_twice__expected)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    net.demand_wire_tx(true);
    net.demand_wire_tx(true);
    BC_REQUIRE(net.wire_tx_demanded());
    BC_REQUIRE(!net.wire_block_demanded());

    net.demand_wire_tx(false);
    BC_REQUIRE(net.wire_tx_demanded());

    net.demand_wire_tx(false);
    BC_REQUIRE(!net.wire_tx_demanded());
}

BC_AUTO_TEST_CASE(net__demand_wire_block__demanded_twice_undemanded_twice__expected)
{
    const logger log{};
    const settings set(test::network_settings());
    net net(set, log);

    net.demand_wire_block(true);
    net.demand_wire_block(true);
    BC_REQUIRE(net.wire_block_demanded());
    BC_REQUIRE(!net.wire_tx_demanded());

    net.demand_wire_block(false);
    BC_REQUIRE(net.wire_block_demanded());

    net.demand_wire_block(false);
    BC_REQUIRE(!net.wire_block_demanded());
}

BC_AUTO_TEST_CASE(net__broadcast__wire_tx_subscribed__expected)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    const auto session = on_strand(net, [&]() NOEXCEPT { return net.attach_service_stranded<mock_service_session>(); });

    std::promise<std::pair<wire_tx::cptr, uint64_t>> promise{};
    session->subscribe<wire_tx>([&](const code&, const wire_tx::cptr& message, uint64_t sender) NOEXCEPT
    {
        promise.set_value({ message, sender });
        return false;
    }, 42);

    const auto expected = system::emplace_shared<const wire_tx>(wire_tx::view::cptr{});
    net.broadcast<wire_tx>(expected, 7);
    const auto result = promise.get_future().get();
    net.close();

    BC_REQUIRE(result.first == expected);
    BC_REQUIRE_EQUAL(result.second, 7u);
}

BC_AUTO_TEST_CASE(net__broadcast__wire_block_subscribed__expected)
{
    const logger log{};
    const settings set(test::network_settings());
    net_accessor net(set, log);
    const auto session = on_strand(net, [&]() NOEXCEPT { return net.attach_service_stranded<mock_service_session>(); });

    std::promise<std::pair<wire_block::cptr, uint64_t>> promise{};
    session->subscribe<wire_block>([&](const code&, const wire_block::cptr& message, uint64_t sender) NOEXCEPT
    {
        promise.set_value({ message, sender });
        return false;
    }, 42);

    const system::settings bitcoin{ selection::mainnet };
    const auto block = system::emplace_shared<const wire_block::view>(bitcoin.genesis_block.to_data(true), true);
    const auto expected = system::emplace_shared<const wire_block>(block, true);
    net.broadcast<wire_block>(expected, 7);
    const auto result = promise.get_future().get();
    net.close();

    BC_REQUIRE(result.first == expected);
    BC_REQUIRE_EQUAL(result.second, 7u);
}

// seed

class mock_session_seed_complete
  : public session_seed
{
public:
    using session_seed::session_seed;

    void start(result_handler&& handler) NOEXCEPT override
    {
        handler(error::success);
    }
};

// Sufficient upon start, with seed connections still running.
class mock_session_seed_running
  : public session_seed
{
public:
    using session_seed::session_seed;

    void start(result_handler&& handler) NOEXCEPT override
    {
        handler(error::success);
    }

    bool seeding() const NOEXCEPT override
    {
        return true;
    }
};

// Seed connections completed just now.
class mock_session_seed_completed_recently
  : public session_seed
{
public:
    using session_seed::session_seed;

    void start(result_handler&& handler) NOEXCEPT override
    {
        handler(error::success);
    }

    steady_clock::time_point completed() const NOEXCEPT override
    {
        return steady_clock::now();
    }
};

// Seed connections completed long before any backoff.
class mock_session_seed_completed_long_ago
  : public session_seed
{
public:
    using session_seed::session_seed;

    void start(result_handler&& handler) NOEXCEPT override
    {
        handler(error::success);
    }

    steady_clock::time_point completed() const NOEXCEPT override
    {
        return steady_clock::now() - std::chrono::hours{ 1 };
    }
};

template <class Session, class Startup = mock_session_seed_complete>
class mock_net_seed
  : public net
{
public:
    using net::net;

    size_t seed_sessions() const NOEXCEPT
    {
        return seed_sessions_;
    }

    // Start, which attaches and retains the startup seed session.
    code start_and_wait() NOEXCEPT
    {
        std::promise<code> started;
        start([&](const code& ec) NOEXCEPT
        {
            started.set_value(ec);
        });

        return started.get_future().get();
    }

    // Seed sessions attached after the startup seed session.
    size_t reseeds() const NOEXCEPT
    {
        return system::floored_subtract(seed_sessions_.load(), one);
    }

    // The seed is posted to the strand, so a subsequent post follows it.
    void seed_and_wait() NOEXCEPT
    {
        seed();
        on_strand(*this, []() NOEXCEPT { return true; });
    }

    code start_hosts() NOEXCEPT override
    {
        return error::success;
    }

    session_manual::ptr attach_manual_session() NOEXCEPT override
    {
        return attach<mock_session_manual>(*this);
    }

    // The first seed session is the startup session.
    session_seed::ptr attach_seed_session() NOEXCEPT override
    {
        if (is_one(++seed_sessions_))
            return attach<Startup>(*this);

        return attach<Session>(*this);
    }

private:
    std::atomic<size_t> seed_sessions_{};

    class mock_session_manual
      : public session_manual
    {
    public:
        using session_manual::session_manual;

        void start(result_handler&& handler) NOEXCEPT override
        {
            handler(error::success);
        }
    };
};

template <class Session>
class closed_mock_net_seed
  : public mock_net_seed<Session>
{
public:
    using mock_net_seed<Session>::mock_net_seed;

    bool closed() const NOEXCEPT override
    {
        return true;
    }
};

// The pool holds the minimum, though none may be usable for a slot.
template <class Session>
class sufficient_mock_net_seed
  : public mock_net_seed<Session>
{
public:
    using mock_net_seed<Session>::mock_net_seed;

    size_t address_count() const NOEXCEPT override
    {
        return this->network_settings().outbound.minimum_address_count();
    }
};

BC_AUTO_TEST_CASE(net__seed__once__one_session)
{
    const logger log{};
    const settings set(test::network_settings());
    mock_net_seed<mock_session_seed_complete> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 1u);
}

BC_AUTO_TEST_CASE(net__seed__startup_running__no_session)
{
    const logger log{};
    const settings set(test::network_settings());
    mock_net_seed<mock_session_seed_complete, mock_session_seed_running> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 0u);
}

BC_AUTO_TEST_CASE(net__seed__twice_running__one_session)
{
    const logger log{};
    const settings set(test::network_settings());
    mock_net_seed<mock_session_seed_running> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 1u);
}

BC_AUTO_TEST_CASE(net__seed__twice_complete__two_sessions)
{
    const logger log{};
    const settings set(test::network_settings());
    mock_net_seed<mock_session_seed_complete> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 2u);
}

BC_AUTO_TEST_CASE(net__seed__no_seeds__no_session)
{
    const logger log{};
    settings set(test::network_settings());
    set.outbound.seeds.clear();
    mock_net_seed<mock_session_seed_complete> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 0u);
}

BC_AUTO_TEST_CASE(net__seed__sufficient_addresses__no_session)
{
    const logger log{};
    const settings set(test::network_settings());
    sufficient_mock_net_seed<mock_session_seed_complete> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 0u);
}

BC_AUTO_TEST_CASE(net__seed__startup_completed_recently__no_session)
{
    const logger log{};
    const settings set(test::network_settings());
    mock_net_seed<mock_session_seed_complete, mock_session_seed_completed_recently> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 0u);
}

BC_AUTO_TEST_CASE(net__seed__twice_completed_recently__one_session)
{
    const logger log{};
    const settings set(test::network_settings());
    mock_net_seed<mock_session_seed_completed_recently> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 1u);
}

BC_AUTO_TEST_CASE(net__seed__twice_completed_long_ago__two_sessions)
{
    const logger log{};
    const settings set(test::network_settings());
    mock_net_seed<mock_session_seed_completed_long_ago> net(set, log);
    BC_REQUIRE_EQUAL(net.start_and_wait(), error::success);
    net.seed_and_wait();
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.reseeds(), 2u);
}

BC_AUTO_TEST_CASE(net__seed__closed__no_session)
{
    const logger log{};
    const settings set(test::network_settings());
    closed_mock_net_seed<mock_session_seed_complete> net(set, log);
    net.seed_and_wait();
    BC_REQUIRE_EQUAL(net.seed_sessions(), 0u);
}

BC_AUTO_TEST_SUITE_END()
