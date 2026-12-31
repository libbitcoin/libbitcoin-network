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
#include "../functional/peer_setup_fixture.hpp"

class compact_session
  : public session_inbound
{
public:
    compact_session(net& network, uint64_t identifier,
        std::promise<channel_peer::ptr>& attached) NOEXCEPT
      : session_inbound(network, identifier), attached_(attached)
    {
    }

protected:
    void attach_protocols(const channel::ptr& channel) NOEXCEPT override
    {
        session_inbound::attach_protocols(channel);
        attached_.set_value(std::dynamic_pointer_cast<channel_peer>(channel));
    }

private:
    std::promise<channel_peer::ptr>& attached_;
};

class compact_net
  : public net
{
public:
    using net::net;
    std::promise<channel_peer::ptr> attached{};

protected:
    session_inbound::ptr attach_inbound_session() NOEXCEPT override
    {
        return attach<compact_session>(*this, attached);
    }
};

struct compact_state
{
    bool accepts{};
    bool wants{};
};

struct protocol_version_70014_setup_fixture
  : peer_net_setup_fixture<compact_net>
{
    protocol_version_70014_setup_fixture()
    {
        settings_.enable_address_v2 = false;
        settings_.enable_compact = true;
    }

    /// The channel's compact block state, once all sent messages are handled.
    compact_state compact()
    {
        using namespace network::messages::peer;
        send(ping{ 42 }, level::bip152);
        BC_REQUIRE_EQUAL(receive<pong>(level::bip152)->nonce, 42_u64);

        const auto channel = net_->attached.get_future().get();
        std::promise<compact_state> state{};
        io::post(channel->strand(), [&]() NOEXCEPT
        {
            state.set_value({ channel->accepts_compact_blocks(),
                channel->wants_compact_blocks() });
        });

        return state.get_future().get();
    }
};

BC_FIXTURE_TEST_SUITE(protocol_version_70014_tests, protocol_version_70014_setup_fixture)

using namespace network::messages::peer;

BC_AUTO_TEST_CASE(protocol_version_70014__handshake__bip152_peer__send_compact_low_bandwidth_version_2)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip152));
    BC_REQUIRE_EQUAL(node_version->value, level::maximum_protocol);

    const auto message = receive<send_compact>(level::bip152);
    BC_REQUIRE(message);
    BC_REQUIRE(!message->high_bandwidth);
    BC_REQUIRE_EQUAL(message->compact_version, send_compact::compact_version_2);
}

BC_AUTO_TEST_CASE(protocol_version_70014__handshake__bip61_peer__no_send_compact)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip61));
    BC_REQUIRE_EQUAL(receive().first, ping::command);
}

BC_AUTO_TEST_CASE(protocol_version_70014__receive_send_compact__none__not_accepted)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip152));

    const auto state = compact();
    BC_REQUIRE(!state.accepts);
    BC_REQUIRE(!state.wants);
}

BC_AUTO_TEST_CASE(protocol_version_70014__receive_send_compact__version_1__not_accepted)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip152));
    send(send_compact{ true, 1 }, level::bip152);

    const auto state = compact();
    BC_REQUIRE(!state.accepts);
    BC_REQUIRE(!state.wants);
}

BC_AUTO_TEST_CASE(protocol_version_70014__receive_send_compact__version_2_low_bandwidth__accepted_not_wanted)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip152));
    send(send_compact{ false, send_compact::compact_version_2 }, level::bip152);

    const auto state = compact();
    BC_REQUIRE(state.accepts);
    BC_REQUIRE(!state.wants);
}

BC_AUTO_TEST_CASE(protocol_version_70014__receive_send_compact__version_2_high_bandwidth__accepted_and_wanted)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip152));
    send(send_compact{ true, send_compact::compact_version_2 }, level::bip152);

    const auto state = compact();
    BC_REQUIRE(state.accepts);
    BC_REQUIRE(state.wants);
}

BC_AUTO_TEST_CASE(protocol_version_70014__receive_send_compact__high_then_low_bandwidth__accepted_not_wanted)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip152));
    send(send_compact{ true, send_compact::compact_version_2 }, level::bip152);
    send(send_compact{ false, send_compact::compact_version_2 }, level::bip152);

    const auto state = compact();
    BC_REQUIRE(state.accepts);
    BC_REQUIRE(!state.wants);
}

BC_AUTO_TEST_SUITE_END()
