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
#include <bitcoin/network/sessions/session_udp.hpp>

#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/net.hpp>
#include <bitcoin/network/sessions/session.hpp>

namespace libbitcoin {
namespace network {

#define CLASS session_udp

using namespace system;
using namespace std::placeholders;

// Bind throws (ok).
// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

session_udp::session_udp(net& network, uint64_t identifier,
    const options_t& options) NOEXCEPT
  : session(network, identifier),
    options_(options),
    name_(options.name)
{
}

// Start/stop sequence.
// ----------------------------------------------------------------------------

void session_udp::start(result_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (!options_.enabled())
    {
        LOGN("Not configured for " << name_ << " clients.");
        handler(error::success);
        unsubscribe_close();
        return;
    }

    session::start(BIND(handle_started, _1, std::move(handler)));
}

void session_udp::handle_started(const code& ec,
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

    LOGN("Sending " << name_ << " to " << options_.clients.size()
        << " clients.");

    for (size_t slot{}; slot < options_.clients.size(); ++slot)
    {
        // Each connector owns its parameters.
        const auto connector = create_service_connector(
        {
            .connect_timeout = network_settings().connect_timeout(options_),
            .maximum_request = options_.maximum_request,
            .minimum_buffer = options_.minimum_response,
            .maximum_buffer = options_.maximum_buffer,
            .context = settings::udp{},
            .bind = options_.binding(slot),
            .slot = slot
        });

        // Subscribe connector to stop desubscriber.
        subscribe_stop([=](const code&) NOEXCEPT
        {
            connector->stop();
            return false;
        });

        start_connect(error::success, options_.clients.at(slot), connector);
    }

    handler(error::success);
}

// Connect cycle.
// ----------------------------------------------------------------------------

void session_udp::start_connect(const code&, const config::endpoint& client,
    const connector::ptr& connector) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Terminates retry loops (and connector is restartable).
    if (stopped())
        return;

    connector->connect(client,
        BIND(handle_connect, _1, _2, client, connector));
}

void session_udp::handle_connect(const code& ec, const socket::ptr& socket,
    const config::endpoint& client, const connector::ptr& connector) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Guard restartable timer (shutdown delay).
    if (stopped())
    {
        if (socket) socket->stop();
        return;
    }

    // Suspension is controlled via connector construction.
    if (ec == error::service_suspended)
    {
        defer(BIND(start_connect, _1, client, connector));
        return;
    }

    // There was an error connecting the channel, so try again after delay.
    if (ec)
    {
        BC_ASSERT_MSG(!socket || socket->stopped(), "unexpected socket");
        LOGS("Failed to connect " << name_ << " client [" << client << "] "
            << ec.message());
        defer(BIND(start_connect, _1, client, connector));
        return;
    }

    const auto channel = create_channel(socket);

    // It is possible for start_channel to directly invoke the handlers.
    start_channel(channel,
        BIND(handle_channel_start, _1, channel),
        BIND(handle_channel_stop, _1, channel, client, connector));
}

// Channel sequence.
// ----------------------------------------------------------------------------

// Clients do not utilize a handshake, so default is bypassed.
void session_udp::attach_handshake(const channel::ptr&,
    result_handler&&) NOEXCEPT
{
    BC_ASSERT(false);
}

// Handshake bypassed, channel remains paused until after protocol attach.
void session_udp::do_attach_handshake(
    const channel::ptr& BC_DEBUG_ONLY(channel),
    const result_handler& handshake) NOEXCEPT
{
    BC_ASSERT_MSG(channel->stranded(), "channel strand");
    BC_ASSERT_MSG(!channel->held(), "gate held before handshake attach");
    handshake(error::success);
}

// Completion sequence.
// ----------------------------------------------------------------------------

void session_udp::handle_channel_start(const code& LOG_ONLY(ec),
    const channel::ptr& LOG_ONLY(channel)) NOEXCEPT
{
    BC_ASSERT(stranded());
    LOGS("Outbound " << name_ << " channel start [" << channel->endpoint()
        << "] " << ec.message());
}

// The channel stopped by hard failure, so reconnect after delay.
void session_udp::handle_channel_stop(const code& LOG_ONLY(ec),
    const channel::ptr& LOG_ONLY(channel), const config::endpoint& client,
    const connector::ptr& connector) NOEXCEPT
{
    BC_ASSERT(stranded());
    LOGS("Outbound " << name_ << " channel stop [" << channel->endpoint()
        << "] " << ec.message());

    defer(BIND(start_connect, error::success, client, connector));
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
