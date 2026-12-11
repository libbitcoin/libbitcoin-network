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

BC_AUTO_TEST_SUITE(session_udp_tests)

// Sends the payload once on the first channel attached.
class mock_session
  : public session_udp
{
public:
    mock_session(net& network, uint64_t identifier, const options_t& options,
        const std::string& payload) NOEXCEPT
      : session_udp(network, identifier, options),
        options_(options),
        payload_(system::to_shared<system::data_chunk>(system::to_chunk(payload)))
    {
    }

    using session::stopped;

    void attach_protocols(const channel::ptr& channel) NOEXCEPT override
    {
        if (attached_.exchange(true))
            return;

        const auto udp = std::dynamic_pointer_cast<channel_udp>(channel);
        io::post(channel->strand(), [this, udp]() NOEXCEPT
        {
            udp->send(payload_, [this](const code& ec) NOEXCEPT
            {
                sent_.set_value(ec);
            });
        });
    }

    channel::ptr create_channel(const socket::ptr& socket) NOEXCEPT override
    {
        datagram_ = socket->datagram();
        return std::make_shared<channel_udp>(log, socket, create_key(),
            network_settings(), options_);
    }

    code sent() NOEXCEPT
    {
        return sent_.get_future().get();
    }

    bool datagram() const NOEXCEPT
    {
        return datagram_.load();
    }

private:
    const options_t& options_;
    const system::chunk_cptr payload_;
    std::atomic_bool attached_{ false };
    std::atomic_bool datagram_{ false };
    std::promise<code> sent_{};
};

static code start(net& instance, const std::shared_ptr<mock_session>& session)
{
    std::promise<code> started{};
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->start([&](const code& ec) NOEXCEPT
        {
            started.set_value(ec);
        });
    });

    return started.get_future().get();
}

static void stop(net& instance, const std::shared_ptr<mock_session>& session)
{
    std::promise<bool> stopped{};
    io::post(instance.strand(), [&]() NOEXCEPT
    {
        session->stop();
        stopped.set_value(true);
    });

    BC_REQUIRE(stopped.get_future().get());
}

BC_AUTO_TEST_CASE(session_udp__start__disabled__success_stopped)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    const settings::udp_server options{ "test" };
    const auto session = std::make_shared<mock_session>(instance, 1, options, "");
    const auto started = start(instance, session);
    const auto stopped = session->stopped();
    instance.close();

    BC_REQUIRE_EQUAL(started, error::success);
    BC_REQUIRE(stopped);
}

BC_AUTO_TEST_CASE(session_udp__start__loopback_client__datagram_received)
{
    const logger log{};
    settings set(test::network_settings());
    net instance(set, log);
    io::context service{};
    io::socket receiver{ service };
    code opened{};
    code bound{};
    receiver.open(io::udp::v4(), opened);
    receiver.bind(test::loopback(), bound);

    settings::udp_server options{ "test" };
    options.clients.emplace_back("127.0.0.1", receiver.local_endpoint().port());
    const auto session = std::make_shared<mock_session>(instance, 1, options, "bs.test:1|c");
    const auto started = start(instance, session);
    const auto sent = session->sent();
    std::string received(64, '\0');
    code read{};
    const auto size = receiver.read_some(io::buffer(received), read);
    stop(instance, session);
    instance.close();

    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(bound, error::success);
    BC_REQUIRE_EQUAL(started, error::success);
    BC_REQUIRE_EQUAL(sent, error::success);
    BC_REQUIRE_EQUAL(read, error::success);
    BC_REQUIRE_EQUAL(received.substr(0, size), "bs.test:1|c");
    BC_REQUIRE(session->datagram());
}

BC_AUTO_TEST_SUITE_END()
