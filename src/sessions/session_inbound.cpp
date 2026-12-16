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
#include <bitcoin/network/sessions/session_inbound.hpp>

#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/net.hpp>
#include <bitcoin/network/protocols/protocols.hpp>
#include <bitcoin/network/sessions/session_peer.hpp>

namespace libbitcoin {
namespace network {

#define CLASS session_inbound

using namespace system;
using namespace std::placeholders;

// Bind throws (ok).
// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

session_inbound::session_inbound(net& network, uint64_t identifier) NOEXCEPT
  : session_peer(network, identifier, network.network_settings().inbound),
    tracker<session_inbound>(network)
{
}

// Properties.
// ----------------------------------------------------------------------------

const session_inbound::options_t& session_inbound::options() const NOEXCEPT
{
    return static_cast<const options_t&>(session_peer::options());
}

// Start/stop sequence.
// ----------------------------------------------------------------------------

void session_inbound::start(result_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (!network_settings().inbound.enabled())
    {
        LOGN("Not configured for inbound peer connections.");
        handler(error::success);
        unsubscribe_close();
        return;
    }

    session_peer::start(BIND(handle_started, _1, std::move(handler)));
}

void session_inbound::handle_started(const code& ec,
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

    LOGN("Accepting " << network_settings().inbound.connections << " peers on "
        << network_settings().inbound.binds.size() << " bindings.");

    handler(do_accept(network_settings().inbound.binds));
}

// private
code session_inbound::do_accept(const config::authorities& binds) NOEXCEPT
{
    BC_ASSERT(stranded());

    for (const auto& bind: binds)
        if (const auto ec = do_accept(create_acceptor(), bind))
            return ec;

    // The sam bridge is treated as a single bind.
    if (network_settings().inbound.bridged())
        if (const auto ec = do_accept(create_acceptor_sam(), {}))
            return ec;

    return error::success;
}

code session_inbound::do_accept(const acceptor::ptr& acceptor,
    const config::authority& bind) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Require that all acceptors at least start.
    if (const auto ec = acceptor->start(bind))
        return ec;

    LOGN("Bound to peer endpoint [" << acceptor->local() << "].");

    // Subscribe acceptor to stop desubscriber.
    subscribe_stop([=](const code&) NOEXCEPT
    {
        acceptor->stop();
        return false;
    });

    start_accept(error::success, acceptor);
    return error::success;
}

// Accept cycle.
// ----------------------------------------------------------------------------

// Attempt to accept peers on each configured endpoint.
void session_inbound::start_accept(const code&,
    const acceptor::ptr& acceptor) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Terminates accept loop (and acceptor is restartable).
    if (stopped())
        return;

    acceptor->accept(BIND(handle_connected, _1, acceptor),
        BIND(handle_accepted, _1, _2, acceptor));
}

void session_inbound::handle_connected(const code& ec,
    const acceptor::ptr& acceptor) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Guard restartable timer (shutdown delay).
    if (stopped())
        return;

    // Suspension is controlled via acceptor construction.
    if (ec == error::service_suspended)
    {
        ////LOGS("Suspended inbound channel start.");
        defer(BIND(start_accept, _1, acceptor));
        return;
    }

    // There was an error accepting the connection, so try again after delay.
    if (ec)
    {
        LOGF("Failed to accept inbound peer connection, " << ec.message());
        defer(BIND(start_accept, _1, acceptor));
        return;
    }

    // Pending handshakes count against the limit, so listen after delay.
    ++handshake_count_;
    const auto pending = ceilinged_add(inbound_channel_count(),
        handshake_count_);
    if (!enabled() || pending >= network_settings().inbound.connections)
    {
        defer(BIND(start_accept, _1, acceptor));
        return;
    }

    // The handshake proceeds independently, so listen again without delay.
    start_accept(error::success, acceptor);
}

void session_inbound::handle_accepted(const code& ec,
    const socket::ptr& socket, const acceptor::ptr& acceptor) NOEXCEPT
{
    BC_ASSERT(stranded());
    handshake_count_ = floored_subtract(handshake_count_, one);

    // Guard restartable timer (shutdown delay).
    if (stopped())
    {
        if (socket) socket->stop();
        return;
    }

    if (ec)
    {
        BC_ASSERT_MSG(!socket || socket->stopped(), "unexpected socket");
        LOGS("Failed to handshake inbound peer connection, " << ec.message());
        return;
    }

    if (!enabled())
    {
        LOGS("Dropping inbound peer connection (disabled).");
        socket->stop();
        return;
    }

    // Could instead stop listening when at limit, though this is simpler.
    if (inbound_channel_count() >= network_settings().inbound.connections)
    {
        LOGS("Dropping peer [" << socket->endpoint() << "] (oversubscribed).");
        socket->stop();
        return;
    }

    if (!whitelisted(socket->address()))
    {
        LOGV("Dropping not whitelisted peer [" << socket->endpoint() << "].");
        socket->stop();
        return;
    }

    if (blacklisted(socket->address()))
    {
        LOGV("Dropping blacklisted peer [" << socket->endpoint() << "].");
        socket->stop();
        return;
    }

    if (!store(socket->address()))
    {
        LOGV("Dropping peer [" << socket->endpoint() << "] (address limit).");
        socket->stop();
        return;
    }

    const auto channel = create_channel(socket);

    LOGS("Accepted peer connection [" << channel->endpoint()
        << "] on binding [" << acceptor->local() << "].");

    start_channel(channel,
        BIND(handle_channel_start, _1, channel),
        BIND(handle_channel_stop, _1, channel));
}

bool session_inbound::blacklisted(const config::address& address) const NOEXCEPT
{
    return network_settings().blacklisted(address);
}

bool session_inbound::whitelisted(const config::address& address) const NOEXCEPT
{
    return network_settings().whitelisted(address);
}

bool session_inbound::enabled() const NOEXCEPT
{
    return true;
}

// Count a connection against the address, false if the address is at limit.
bool session_inbound::store(const config::address& address) NOEXCEPT
{
    BC_ASSERT(stranded());

    const auto limit = network_settings().inbound.address_connections;
    if (is_zero(limit))
        return true;

    auto& count = addresses_[address.to_host()];
    if (count >= limit)
        return false;

    ++count;
    return true;
}

void session_inbound::unstore(const config::address& address) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (is_zero(network_settings().inbound.address_connections))
        return;

    const auto it = addresses_.find(address.to_host());
    if (is_one(it->second))
        addresses_.erase(it);
    else
        --it->second;
}

// Completion sequence.
// ----------------------------------------------------------------------------
void session_inbound::handle_channel_start(const code&,
    const channel::ptr&) NOEXCEPT
{
    BC_ASSERT(stranded());
    ////LOGS("Inbound channel start [" << channel->endpoint() << "] "
    ////    << ec.message());
}

void session_inbound::attach_protocols(
    const channel::ptr& channel) NOEXCEPT
{
    BC_ASSERT_MSG(channel->stranded(), "channel strand");
    BC_ASSERT_MSG(channel->held() || channel->stopped(), "gate not held");

    using namespace messages::peer;
    const auto self = shared_from_this();
    const auto peer = std::dynamic_pointer_cast<channel_peer>(channel);

    // Alert is deprecated, independent of version.
    if (peer->is_negotiated(level::alert_message) && network_settings().enable_alert)
        channel->attach<protocol_alert_311>(self)->start();

    // Reject is deprecated, independent of version.
    if (peer->is_negotiated(level::bip61) && network_settings().enable_reject)
        channel->attach<protocol_reject_70002>(self)->start();

    if (peer->is_negotiated(level::bip31))
        channel->attach<protocol_ping_60001>(self)->start();
    else if (peer->is_negotiated(level::version_message))
        channel->attach<protocol_ping_106>(self)->start();

    // Attach is overridden to disable inbound address protocols.

    if (network_settings().enable_address)
    {
        // Sending address v2 is enabled in handshake.
        if (network_settings().enable_address_v2 &&
            peer->wants_address_v2())
            channel->attach<protocol_address_out_70016>(self)->start();
        else if (peer->is_negotiated(level::get_address_message))
            channel->attach<protocol_address_out_209>(self)->start();
        ////else if (peer->is_negotiated(level::version_message))
        ////    channel->attach<protocol_address_out_106>(self)->start();
    }
}

void session_inbound::handle_channel_stop(const code& LOG_ONLY(ec),
    const channel::ptr& channel) NOEXCEPT
{
    BC_ASSERT(stranded());
    LOGS("Inbound peer channel stop [" << channel->endpoint() << "] "
        << ec.message());

    unstore(channel->address());
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
