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
#include <bitcoin/network/protocols/protocol_peer.hpp>

#include <bitcoin/network/channels/channels.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/net/net.hpp>
#include <bitcoin/network/protocols/protocol.hpp>
#include <bitcoin/network/sessions/sessions.hpp>

namespace libbitcoin {
namespace network {

#define CLASS protocol_peer

using namespace system;
using namespace messages::peer;
using namespace std::placeholders;

protocol_peer::protocol_peer(const session::ptr& session,
    const channel::ptr& channel) NOEXCEPT
  : protocol(session, channel),
    channel_(std::dynamic_pointer_cast<channel_peer>(channel)),
    session_(std::dynamic_pointer_cast<session_peer>(session))
{
}

// Properties.
// ----------------------------------------------------------------------------
// Public properties may be accessed outside strand, except during handshake
// protocol operation. Thread safety requires setters are never invoked outside
// of handshake protocol (start handler).

bool protocol_peer::encrypted() const NOEXCEPT
{
    return channel_->encrypted();
}

size_t protocol_peer::start_height() const NOEXCEPT
{
    return channel_->start_height();
}

version::cptr protocol_peer::peer_version() const NOEXCEPT
{
    return channel_->peer_version();
}

// Call only from handshake (version protocol), for thread safety.
void protocol_peer::set_peer_version(const version::cptr& value) NOEXCEPT
{
    channel_->set_peer_version(value);
}

uint32_t protocol_peer::negotiated_version() const NOEXCEPT
{
    return channel_->negotiated_version();
}

// Call only from handshake (version protocol), for thread safety.
void protocol_peer::set_negotiated_version(uint32_t value) NOEXCEPT
{
    channel_->set_negotiated_version(value);
}

bool protocol_peer::wants_address_v2() const NOEXCEPT
{
    return channel_->wants_address_v2();
}

// Call only from handshake (version protocol), for thread safety.
void protocol_peer::set_wants_address_v2() NOEXCEPT
{
    channel_->set_wants_address_v2();
}

bool protocol_peer::accepts_compact_blocks() const NOEXCEPT
{
    return channel_->accepts_compact_blocks();
}

bool protocol_peer::wants_compact_blocks() const NOEXCEPT
{
    return channel_->wants_compact_blocks();
}

// Call only from the version protocol, for thread safety.
void protocol_peer::set_compact_blocks(bool high_bandwidth) NOEXCEPT
{
    channel_->set_compact_blocks(high_bandwidth);
}

bool protocol_peer::wants_witness_tx() const NOEXCEPT
{
    return channel_->wants_witness_tx();
}

// Call only from handshake (version protocol), for thread safety.
void protocol_peer::set_wants_witness_tx() NOEXCEPT
{
    channel_->set_wants_witness_tx();
}

address protocol_peer::selfs() const NOEXCEPT
{
    const auto time_now = unix_time();
    const auto services = session_->services_provided();
    auto selfs = network_settings().inbound.selfs;

    // The sam self is derived from its key, not configured.
    if (const auto& self = network_settings().inbound.self)
        selfs.push_back(self);

    address message{};
    message.addresses.reserve(selfs.size());
    for (const auto& self: selfs)
    {
        auto item = self.to_address_item(time_now, services);
        if (network_settings().gossiped(item))
        {
            message.addresses.push_back(std::move(item));
        }
        else
        {
            LOGN("Self [" << self << "] network is not gossiped.");
        }
    }

    return message;
}

registry::counters_t protocol_peer::sent_by_message() const NOEXCEPT
{
    return channel_->sent_by_message();
}

registry::counters_t protocol_peer::received_by_message() const NOEXCEPT
{
    return channel_->received_by_message();
}

registry::counters_t protocol_peer::messages_sent() const NOEXCEPT
{
    return channel_->messages_sent();
}

registry::counters_t protocol_peer::messages_received() const NOEXCEPT
{
    return channel_->messages_received();
}

steady_clock::duration protocol_peer::ping_time() const NOEXCEPT
{
    return channel_->ping_time();
}

steady_clock::duration protocol_peer::minimum_ping_time() const NOEXCEPT
{
    return channel_->minimum_ping_time();
}

steady_clock::duration protocol_peer::pending_ping_time() const NOEXCEPT
{
    return channel_->pending_ping_time();
}

void protocol_peer::set_ping() NOEXCEPT
{
    channel_->set_ping();
}

void protocol_peer::set_pong() NOEXCEPT
{
    channel_->set_pong();
}

uint64_t protocol_peer::minimum_fee() const NOEXCEPT
{
    return channel_->minimum_fee();
}

void protocol_peer::set_minimum_fee(uint64_t value) NOEXCEPT
{
    channel_->set_minimum_fee(value);
}

// Addresses.
// ----------------------------------------------------------------------------
// Channel and network strands share same pool, and as long as job is running in
// pool, it continues to accept work. Therefore handlers are not orphaned during
// stop as long as they remain in pool.

size_t protocol_peer::address_count() const NOEXCEPT
{
    return session_->address_count();
}

void protocol_peer::fetch(address_handler&& handler) NOEXCEPT
{
    session_->fetch(
        BIND(handle_fetch, _1, _2, std::move(handler)));
}

void protocol_peer::handle_fetch(const code& ec, const address_cptr& message,
    const address_handler& handler) NOEXCEPT
{
    // Return to channel strand.
    io::post(channel_->strand(),
        std::bind(handler, ec, message));
}

void protocol_peer::save(const address_cptr& message,
    count_handler&& handler) NOEXCEPT
{
    session_->save(message,
        BIND(handle_save, _1, _2, std::move(handler)));
}

void protocol_peer::handle_save(const code& ec, size_t accepted,
    const count_handler& handler) NOEXCEPT
{
    // Return to channel strand.
    io::post(channel_->strand(),
        std::bind(handler, ec, accepted));
}

} // namespace network
} // namespace libbitcoin
