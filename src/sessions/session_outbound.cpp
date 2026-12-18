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
#include <bitcoin/network/sessions/session_outbound.hpp>

#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/net.hpp>
#include <bitcoin/network/protocols/protocols.hpp>
#include <bitcoin/network/sessions/session_peer.hpp>

namespace libbitcoin {
namespace network {

#define CLASS session_outbound

using namespace system;
using namespace config;
using namespace messages::peer;
using namespace std::placeholders;

// Bind throws (ok).
// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

session_outbound::session_outbound(net& network, uint64_t identifier) NOEXCEPT
  : session_peer(network, identifier, network.network_settings().outbound),
    tracker<session_outbound>(network),
    connections_(network.network_settings().outbound.connections)
{
}

// Properties.
// ----------------------------------------------------------------------------

const session_outbound::options_t& session_outbound::options() const NOEXCEPT
{
    return static_cast<const options_t&>(session_peer::options());
}

// Start/stop sequence.
// ----------------------------------------------------------------------------

void session_outbound::start(result_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (!network_settings().outbound.enabled())
    {
        LOGN("Not configured for outbound peer connections.");
        handler(error::success);
        unsubscribe_close();
        return;
    }

    if (is_zero(address_count()))
    {
        LOGN("Configured for outbound but no addresses.");
        handler(error::address_not_found);
        unsubscribe_close();
        return;
    }

    if (!network_settings().enable_address)
    {
        LOGN("Address protocol disabled, may cause empty address pool.");
    }

    session_peer::start(BIND(handle_started, _1, std::move(handler)));
}

void session_outbound::handle_started(const code& ec,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());
    BC_ASSERT_MSG(!stopped(), "session stopped in start");

    if (ec)
    {
        handler(ec);
        unsubscribe_close();
        return;
    }

    LOG_ONLY(const auto batch = network_settings().outbound.connect_batch_size;)
    LOGN("Create " << connections_ << " connections " << batch << " at a time.");

    for (size_t slot{}; slot < connections_; ++slot)
        start_connect(error::success, slot);

    // This is the end of the start sequence (actually at connector->connect).
    handler(error::success);
}

// Connection count.
// ----------------------------------------------------------------------------

size_t session_outbound::connections() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return connections_;
}

// Applied at start if the session is not started.
void session_outbound::set_connections(size_t count) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (count == connections_)
        return;

    const auto previous = connections_;
    connections_ = count;

    if (stopped())
        return;

    LOGN("Changing " << previous << " connections to " << count << ".");

    // Drop the slots at or above the count (each ends upon its channel stop).
    if (count < previous)
    {
        broadcast<terminator>(to_shared<terminator>(error::channel_dropped,
            count), zero);
        return;
    }

    // Start the slots from the previous count to the new count.
    for (auto slot = previous; slot < count; ++slot)
        start_connect(error::success, slot);
}

// Connnect cycle.
// ----------------------------------------------------------------------------

// Attempt to connect one peer using a batch of connectors.
void session_outbound::start_connect(const code&, size_t slot) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Terminates retry loops.
    if (stopped())
        return;

    // Ends the slot when at or above the connection count.
    if (slot >= connections_)
        return;

    // Create a set of connectors for batched stop.
    const auto connectors = create_connectors(
        network_settings().outbound.connect_batch_size, slot);

    // Subscribe connector set to stop desubscriber.
    const auto key = subscribe_stop([=](const code&) NOEXCEPT
    {
        for (const auto& connector: *connectors)
            connector->stop();
        return false;
    });

    // Bogus warning, this pointer is copied into std::bind().
    BC_PUSH_WARNING(NO_UNUSED_LOCAL_SMART_PTR)
    const auto racer = std::make_shared<race>(connectors->size());
    const auto members = std::make_shared<batch>();
    BC_POP_WARNING()
            
    // Race to first success or last failure.
    racer->start(BIND(handle_connect, _1, _2, key, slot, members));

    // Attempt to connect with unique address for each connector of batch.
    for (const auto& connector: *connectors)
        take(family(slot), BIND(do_one, _1, _2, key, racer, members,
            connector));
}

// Attempt to connect the given peer and invoke handle_one.
void session_outbound::do_one(const code& ec, const config::address& peer,
    object_key key, const race::ptr& racer, const batch::ptr& members,
    const connector::ptr& connector) NOEXCEPT
{
    BC_ASSERT(stranded());
    ////COUNT(events::outbound1, key);

    if (ec)
    {
        ////LOGS("Address pool is empty.");
        racer->finish(ec, nullptr);
        return;
    }

    ++members->drawn;

    // Guard restartable connector (shutdown delay).
    if (stopped())
    {
        restore(peer, BIND(handle_reclaim, _1));
        racer->finish(error::service_stopped, nullptr);
        return;
    }

    connector->connect(peer, BIND(handle_one, _1, _2, key, peer, racer,
        members));
}

// Handle each do_one connection attempt, stopping on first success.
void session_outbound::handle_one(const code& ec, const socket::ptr& socket,
    object_key key, const config::address& peer, const race::ptr& racer,
    const batch::ptr& members) NOEXCEPT
{
    BC_ASSERT(stranded());
    ////COUNT(events::outbound2, key);

    // A failed connect as unreachable is decided once its batch completes.
    if (!socket && batch_reclaim(ec))
    {
        members->unreachable.push_back(peer);
    }
    else
    {
        // Timeout attributes nothing, any other outcome attributes unreachable
        // members to their address.
        if (ec != error::operation_timeout)
            members->attributable = true;

        // Without a socket, reclaim below cannot restore the address.
        if (ec == error::service_suspended || (!socket && maybe_reclaim(ec)))
            restore(peer, BIND(handle_reclaim, _1));
    }

    // Winner in quality race is first to pass success.
    if (racer->finish(ec, socket))
    {
        // Since there is a winner, accelerate connector stop.
        notify(key);
        return;
    }

    // Stop socket and reclaim address if not the winning finisher.
    reclaim(ec, socket);
}

// Handle the singular batch result.
void session_outbound::handle_connect(const code& ec,
    const socket::ptr& socket, object_key key, size_t slot,
    const batch::ptr& members) NOEXCEPT
{
    BC_ASSERT(stranded());
    ////COUNT(events::outbound3, key);

    // Unregister connectors, in case there was no winner.
    notify(key);

    // Two unattributable failures, one if unbatched, imply a local outage.
    const auto& outbound = network_settings().outbound;
    const auto minimum = std::min<size_t>(two, outbound.connect_batch_size);
    if (members->drawn >= minimum && !members->attributable)
    {
        const auto pool = outbound.host_pool_capacity;
        const auto room = floored_subtract(pool, address_count());
        const auto count = std::min(room, members->unreachable.size());
        for (size_t index{}; index < count; ++index)
            restore(members->unreachable.at(index), BIND(handle_reclaim, _1));
    }

    // Guard restartable timer (shutdown delay).
    if (stopped())
    {
        reclaim(ec, socket);
        return;
    }

    // Ends the slot when at or above the connection count.
    if (slot >= connections_)
    {
        reclaim(ec, socket);
        return;
    }

    if (ec == error::address_not_found)
    {
        LOGS("Address pool is empty.");
        seed();
        defer(network_settings().connect_timeout(options()),
            BIND(start_connect, _1, slot));
        return;
    }

    // There was an error connecting a channel, so try again after delay.
    if (ec)
    {
        if (ec == error::connect_failed ||
            ec == error::net_unreachable ||
            ec == error::host_unreachable ||
            ec == error::connection_refused ||
            ec == error::operation_timeout ||
            ec == error::service_suspended ||
            ec == error::socks_failure ||
            ec == error::socks_net_unreachable ||
            ec == error::socks_host_unreachable ||
            ec == error::socks_connection_refused)
        {
            LOGV("Failed to connect outbound address, " << ec.message());
        }
        else
        {
            LOGS("Failed to connect outbound address, " << ec.message());
        }

        // Avoid tight loop with delay timer.
        defer(BIND(start_connect, _1, slot));
        return;
    }

    const auto channel = create_channel(socket);

    start_channel(channel,
        BIND(handle_channel_start, _1, channel),
        BIND(handle_channel_stop, _1, channel, slot));
}

void session_outbound::attach_handshake(const channel::ptr& channel,
    result_handler&& handler) NOEXCEPT
{
    // outbound session requires peer provides services_required.
    session_peer::attach_handshake(channel, std::move(handler));
}

void session_outbound::handle_channel_start(const code&,
    const channel::ptr&) NOEXCEPT
{
    BC_ASSERT(stranded());

    ////LOGS("Outbound channel start [" << channel->endpoint() << "] "
    ////    << ec.message());
}

void session_outbound::attach_protocols(
    const channel::ptr& channel) NOEXCEPT
{
    session_peer::attach_protocols(channel);
}

void session_outbound::handle_channel_stop(const code& ec,
    const channel::ptr& channel, size_t slot) NOEXCEPT
{
    BC_ASSERT(stranded());

    ////LOGS("Outbound channel stop [" << channel->endpoint() << "] "
    ////    << ec.message());

    reclaim(ec, channel);

    // May still be tight iteration given fast handshake failure.
    start_connect(ec, slot);
}

// private
hosts::family session_outbound::family(size_t slot) const NOEXCEPT
{
    if (options().proxied())
        return hosts::family::any;

    const auto nic = options().binding(slot).address();
    return nic.is_unspecified() ? hosts::family::any :
        nic.is_v4() ? hosts::family::ipv4 : hosts::family::ipv6;
}

// Address reclaim and socket/channel stop.
// ----------------------------------------------------------------------------
// private

inline bool session_outbound::maybe_reclaim(const code& ec) const NOEXCEPT
{
    // Bypass if host pool is full (don't allow these to evict others).
    if (address_count() >= network_settings().outbound.host_pool_capacity)
        return false;

    // Failures that might work later, not attributable to address. Address that
    // connected is not cause of unreachable failure.
    return ec == error::operation_timeout
        || ec == error::channel_timeout
        || ec == error::peer_disconnect
        || ec == error::insufficient_buffer
        || batch_reclaim(ec);
}

inline bool session_outbound::batch_reclaim(const code& ec) const NOEXCEPT
{
    // Unreachable, from a local outage or a missing route to the address.
    return ec == error::net_unreachable
        || ec == error::host_unreachable
        || ec == error::socks_net_unreachable
        || ec == error::socks_host_unreachable;
}

inline bool session_outbound::always_reclaim(const code& ec) const NOEXCEPT
{
    // Terminations that worked or might have worked.
    return ec == error::success
        || ec == error::operation_canceled
        || ec == error::channel_dropped
        || ec == error::channel_expired;
}

// Use initial address time and services, since connection not completed.
void session_outbound::reclaim(const code& ec,
    const socket::ptr& socket) NOEXCEPT
{
    if (!socket)
        return;

    // Reclaiming address implies socket must be stopped.
    socket->stop();

    // protocol_violation is not reclaimed.
    if (stopped() || always_reclaim(ec) || maybe_reclaim(ec))
    {
        restore(socket->address(), BIND(handle_reclaim, _1));
    }
}

// Set address to current time and services from peer version message.
void session_outbound::reclaim(const code& ec,
    const channel::ptr& channel) NOEXCEPT
{
    if (!channel)
        return;

    // Reclaiming address implies channel must be stopped.
    channel->stop(error::operation_canceled);

    if (stopped() || always_reclaim(ec) || maybe_reclaim(ec))
    {
        const auto peer = std::dynamic_pointer_cast<channel_peer>(channel);
        restore(peer->get_updated_address(), BIND(handle_reclaim, _1));
    }
}

void session_outbound::handle_reclaim(const code&) const NOEXCEPT
{
    BC_ASSERT(stranded());
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
