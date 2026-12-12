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

BC_AUTO_TEST_SUITE(channel_udp_tests)

static const settings::udp_server udp_options{ "test" };

// A loopback udp receiver and a channel connected to it.
struct channel_udp_fixture
{
    channel_udp_fixture()
      : receiver(service)
    {
        code ec{};
        receiver.open(io::udp::v4(), ec);
        BC_REQUIRE(!ec);
        receiver.bind(test::loopback(), ec);
        BC_REQUIRE(!ec);
    }

    ~channel_udp_fixture()
    {
        if (channel) channel->stop(error::service_stopped);
        pool.stop();
        BC_REQUIRE(pool.join());
    }

    // Connect a udp channel to the endpoint.
    channel_udp::ptr connect(const io::endpoint& target)
    {
        socket::parameters params
        {
            .maximum_request = 42,
            .maximum_buffer = udp_options.maximum_buffer,
            .context = settings::udp{}
        };

        const auto socket = std::make_shared<network::socket>(log,
            pool.service(), params, config::address{}, config::endpoint{},
            false);

        std::promise<code> connected{};
        socket->connect({ target }, [&](const code& ec) NOEXCEPT
        {
            connected.set_value(ec);
        });

        BC_REQUIRE_EQUAL(connected.get_future().get(), error::success);
        channel = std::make_shared<channel_udp>(log, socket, 42, set,
            udp_options);
        return channel;
    }

    // Send the text on the channel and await its completion.
    code send(const std::string& text)
    {
        std::promise<code> sent{};
        const auto payload = system::to_shared<system::data_chunk>(
            system::to_chunk(text));
        channel->send(payload, [&](const code& ec) NOEXCEPT
        {
            sent.set_value(ec);
        });

        return sent.get_future().get();
    }

    // Resume the channel (arms the discarding read).
    void resume()
    {
        std::promise<bool> resumed{};
        io::post(channel->strand(), [&]() NOEXCEPT
        {
            channel->resume();
            resumed.set_value(true);
        });

        BC_REQUIRE(resumed.get_future().get());
    }

    const logger log{};
    const settings set{ test::network_settings() };
    threadpool pool{ 2 };
    io::context service{};
    io::socket receiver;
    channel_udp::ptr channel{};
};

BC_AUTO_TEST_CASE(channel_udp__transient__loss_codes__true)
{
    BC_REQUIRE(channel_udp::transient(error::connection_refused));
    BC_REQUIRE(channel_udp::transient(error::host_unreachable));
    BC_REQUIRE(channel_udp::transient(error::net_unreachable));
    BC_REQUIRE(channel_udp::transient(error::peer_disconnect));
    BC_REQUIRE(channel_udp::transient(error::would_block));
    BC_REQUIRE(channel_udp::transient(error::insufficient_buffer));
}

BC_AUTO_TEST_CASE(channel_udp__transient__hard_codes__false)
{
    BC_REQUIRE(!channel_udp::transient(error::success));
    BC_REQUIRE(!channel_udp::transient(error::bad_stream));
    BC_REQUIRE(!channel_udp::transient(error::channel_stopped));
    BC_REQUIRE(!channel_udp::transient(error::operation_canceled));
    BC_REQUIRE(!channel_udp::transient(error::unknown));
}

BC_AUTO_TEST_CASE(settings__udp_server__defaults__expected)
{
    const settings::udp_server instance{ "test" };
    BC_REQUIRE(instance.clients.empty());
    BC_REQUIRE_EQUAL(instance.inactivity_minutes, 0u);
    BC_REQUIRE_EQUAL(instance.expiration_minutes, 0u);
    BC_REQUIRE(!instance.enabled());
}

BC_AUTO_TEST_CASE(settings__udp_server__client__enabled)
{
    settings::udp_server instance{ "test" };
    instance.clients.emplace_back("127.0.0.1", 8125_u16);
    BC_REQUIRE(instance.enabled());
}

BC_FIXTURE_TEST_CASE(channel_udp__send__connected__one_datagram_each, channel_udp_fixture)
{
    connect(receiver.local_endpoint());
    std::string received1(64, '\0');
    std::string received2(64, '\0');
    code read1{};
    code read2{};
    const auto sent1 = send("bs.one:1|c");
    const auto sent2 = send("bs.two:2|g");
    const auto size1 = receiver.read_some(io::buffer(received1), read1);
    const auto size2 = receiver.read_some(io::buffer(received2), read2);
    const auto stopped = channel->stopped();
    BC_REQUIRE_EQUAL(sent1, error::success);
    BC_REQUIRE_EQUAL(sent2, error::success);
    BC_REQUIRE_EQUAL(read1, error::success);
    BC_REQUIRE_EQUAL(read2, error::success);
    BC_REQUIRE_EQUAL(received1.substr(0, size1), "bs.one:1|c");
    BC_REQUIRE_EQUAL(received2.substr(0, size2), "bs.two:2|g");
    BC_REQUIRE(!stopped);
}

BC_FIXTURE_TEST_CASE(channel_udp__send__unreachable_client__channel_not_stopped, channel_udp_fixture)
{
    connect(test::refuser());
    resume();
    const auto sent1 = send("bs.one:1|c");
    const auto sent2 = send("bs.two:2|c");
    const auto sent3 = send("bs.three:3|c");
    const auto stopped = channel->stopped();
    BC_REQUIRE(!sent1 || channel_udp::transient(sent1));
    BC_REQUIRE(!sent2 || channel_udp::transient(sent2));
    BC_REQUIRE(!sent3 || channel_udp::transient(sent3));
    BC_REQUIRE(!stopped);
}

BC_AUTO_TEST_SUITE_END()
