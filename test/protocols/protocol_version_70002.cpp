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

class network_required_session
  : public session_inbound
{
public:
    using session_inbound::session_inbound;

    uint64_t services_required() const NOEXCEPT override
    {
        return messages::peer::service::node_network;
    }
};

class network_required_net
  : public net
{
public:
    using net::net;

protected:
    session_inbound::ptr attach_inbound_session() NOEXCEPT override
    {
        return attach<network_required_session>(*this);
    }
};

template <typename Net = net>
struct protocol_version_70002_setup_fixture
  : peer_net_setup_fixture<Net>
{
    protocol_version_70002_setup_fixture()
    {
        this->settings_.protocol_maximum = messages::peer::level::bip61;
        this->settings_.enable_reject = true;
    }
};

BC_FIXTURE_TEST_SUITE(protocol_version_70002_tests, protocol_version_70002_setup_fixture<>)

using namespace network::messages::peer;

BC_AUTO_TEST_CASE(protocol_version_70002__handshake__bip61_maximum__bip61_node_version)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip61));
    BC_REQUIRE_EQUAL(node_version->value, level::bip61);
    BC_REQUIRE(!node_version->relay);
}

BC_AUTO_TEST_CASE(protocol_version_70002__handshake__relay_enabled__relay_node_version)
{
    settings_.enable_relay = true;
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip61));
    BC_REQUIRE(node_version->relay);
}

BC_AUTO_TEST_CASE(protocol_version_70002__receive_reject__during_handshake__handshake)
{
    BC_REQUIRE(open());
    send_version(level::bip61, service::node_none, network::unix_time());
    send(reject{ version::command, reject::reason_code::obsolete, "obsolete", {} }, level::bip61);
    BC_REQUIRE(receive_handshake(level::bip61));
    send(version_acknowledge{}, level::bip61);

    send(ping{ 42 }, level::bip61);
    BC_REQUIRE_EQUAL(receive<pong>(level::bip61)->nonce, 42_u64);
}

BC_AUTO_TEST_CASE(protocol_version_70002__receive_version__duplicate_after_handshake__dropped)
{
    BC_REQUIRE(open());
    BC_REQUIRE(handshake(level::bip61));
    send_version(level::bip61, service::node_none, network::unix_time());
    BC_REQUIRE(dropped());
}

BC_AUTO_TEST_CASE(protocol_version_70002__receive_version__below_minimum__dropped)
{
    settings_.protocol_minimum = level::bip61;
    BC_REQUIRE(open());
    send_version(level::bip37, service::node_none, network::unix_time());
    BC_REQUIRE(dropped());
}

BC_AUTO_TEST_CASE(protocol_version_70002__receive_version__below_minimum__obsolete_reject)
{
    settings_.protocol_minimum = level::bip61;
    BC_REQUIRE(open());
    send_version(level::bip37, service::node_none, network::unix_time());
    BC_REQUIRE(receive<reject>(level::bip61)->code == reject::reason_code::obsolete);
}

BC_FIXTURE_TEST_CASE(protocol_version_70002__receive_version__insufficient_services__nonstandard_reject, protocol_version_70002_setup_fixture<network_required_net>)
{
    BC_REQUIRE(open());
    send_version(level::bip61, service::node_none, network::unix_time());
    BC_REQUIRE(receive<reject>(level::bip61)->code == reject::reason_code::nonstandard);
}

BC_AUTO_TEST_CASE(protocol_version_70002__receive_version__reject_disabled_below_minimum__dropped)
{
    settings_.enable_reject = false;
    settings_.protocol_minimum = level::bip61;
    BC_REQUIRE(open());
    send_version(level::bip37, service::node_none, network::unix_time());
    BC_REQUIRE(dropped());
}

BC_AUTO_TEST_CASE(protocol_version_70002__receive_version__invalid_services__dropped)
{
    BC_REQUIRE(open());
    send_version(level::bip61, settings_.invalid_services, network::unix_time());
    BC_REQUIRE(dropped());
}

BC_AUTO_TEST_CASE(protocol_version_70002__receive_version__timestamp_skew__dropped)
{
    BC_REQUIRE(open());
    send_version(level::bip61, service::node_none, network::unix_time() - (settings_.maximum_skew_minutes + 10u) * 60u);
    BC_REQUIRE(dropped());
}

BC_AUTO_TEST_CASE(protocol_version_70002__shake__no_peer_version__timeout_dropped)
{
    settings_.handshake_timeout_seconds = 1;
    BC_REQUIRE(open());
    BC_REQUIRE(dropped());
}

BC_AUTO_TEST_SUITE_END()
