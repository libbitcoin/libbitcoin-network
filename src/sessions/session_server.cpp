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
#include <bitcoin/network/sessions/session_server.hpp>

#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/net.hpp>
#include <bitcoin/network/sessions/session.hpp>

namespace libbitcoin {
namespace network {

#define CLASS session_server

using namespace system;
using namespace std::placeholders;

// Bind throws (ok).
// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

session_server::session_server(net& network, uint64_t identifier,
    const options_t& options, uint8_t service) NOEXCEPT
  : session(network, identifier),
    network_(network),
    options_(options),
    name_(options.name),
    service_(service)
{
}

// Start/stop sequence.
// ----------------------------------------------------------------------------

void session_server::start(result_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (!options_.enabled())
    {
        LOGN("Not configured for " << name_ << " connections.");
        handler(error::success);
        unsubscribe_close();
        return;
    }

    session::start(BIND(handle_started, _1, std::move(handler)));
}

void session_server::handle_started(const code& ec,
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

    LOGN("Accepting " << options_.connections << " " << name_
        << " connections on " << options_.binds.size()
        << " clear, " << (options_.secure() ? options_.safes.size() : zero)
        << " private" << (options_.authenticate() ? " authenticated" : "")
        << ", and " << options_.ipcs.size() << " unix bindings.");

    if (options_.secure())
    {
        if (const auto code = do_accept(options_.safes,
            options_.secure_context(), true))
        {
            handler(code);
            return;
        }
    }

    if (const auto code = do_accept_unix(options_.ipcs,
        options_.clear_context()))
    {
        handler(code);
        return;
    }

    handler(do_accept(options_.binds, options_.clear_context(), false));
}

zmtp::role session_server::role() const NOEXCEPT
{
    return zmtp::role::undefined;
}

// private
code session_server::do_accept(const config::authorities& binds,
    const socket::context& context, bool secure) NOEXCEPT
{
    BC_ASSERT(stranded());

    for (const auto& bind: binds)
    {
        // Each acceptor owns its parameters.
        const auto acceptor = create_service(
        {
            .connect_timeout = network_settings().connect_timeout(options_),
            .maximum_request = options_.maximum_request,
            .minimum_buffer = options_.minimum_response,
            .maximum_buffer = options_.maximum_buffer,
            .context = context,
            .role = role()
        });

        // Require that all acceptors at least start.
        if (const auto ec = acceptor->start(bind))
            return ec;

        LOGN("Bound to " << (secure ? "private " : "clear ")
            << name_ << " endpoint [" << acceptor->local() << "].");

        // Subscribe acceptor to stop desubscriber.
        subscribe_stop([=](const code&) NOEXCEPT
        {
            acceptor->stop();
            return false;
        });

        start_accept(error::success, acceptor, secure);
    }

    return error::success;
}

// private
code session_server::do_accept_unix(const std::vector<std::string>& paths,
    const socket::context& context) NOEXCEPT
{
    BC_ASSERT(stranded());

    for (const auto& path: paths)
    {
        const auto acceptor = create_service(
        {
            .connect_timeout = network_settings().connect_timeout(options_),
            .maximum_request = options_.maximum_request,
            .minimum_buffer = options_.minimum_response,
            .maximum_buffer = options_.maximum_buffer,
            .context = context,
            .role = role()
        });

        if (const auto ec = acceptor->start_unix(path))
            return ec;

        LOGN("Bound to unix " << name_ << " endpoint [" << path << "].");

        subscribe_stop([=](const code&) NOEXCEPT
        {
            acceptor->stop();
            return false;
        });

        start_accept(error::success, acceptor, false);
    }

    return error::success;
}

// Accept cycle.
// ----------------------------------------------------------------------------

// Attempt to accept clients on each configured endpoint.
void session_server::start_accept(const code&,
    const acceptor::ptr& acceptor, bool secure) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Terminates accept loop (and acceptor is restartable).
    if (stopped())
        return;

    acceptor->accept(BIND(handle_connected, _1, acceptor, secure),
        BIND(handle_accepted, _1, _2, acceptor, secure));
}

void session_server::handle_connected(const code& ec,
    const acceptor::ptr& acceptor, bool secure) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Guard restartable timer (shutdown delay).
    if (stopped())
        return;

    // Suspension is controlled via acceptor construction.
    if (ec == error::service_suspended)
    {
        ////LOGS("Suspended " << name_ << " channel start.");
        defer(BIND(start_accept, _1, acceptor, secure));
        return;
    }

    // There was an error accepting the connection, so try again.
    if (ec)
    {
        [[maybe_unused]] const auto kind = !acceptor->unix_path().empty() ?
            "unix " : (secure ? "private " : "clear ");
        LOGF("Failed to accept " << kind
            << name_ << " connection, " << ec.message());
        ////defer(BIND(start_accept, _1, acceptor, secure));
        start_accept(error::success, acceptor, secure);
        return;
    }

    // Pending handshakes count against the limit, so listen after delay.
    ++handshake_count_;
    const auto pending = ceilinged_add(channel_count_, handshake_count_);
    if (!enabled() || pending >= options_.connections)
    {
        defer(BIND(start_accept, _1, acceptor, secure));
        return;
    }

    // The handshake proceeds independently, so listen again without delay.
    start_accept(error::success, acceptor, secure);
}

void session_server::handle_accepted(const code& ec, const socket::ptr& socket,
    const acceptor::ptr& acceptor, bool secure) NOEXCEPT
{
    BC_ASSERT(stranded());
    handshake_count_ = floored_subtract(handshake_count_, one);

    // Guard restartable timer (shutdown delay).
    if (stopped())
    {
        if (socket) socket->stop();
        return;
    }

    const auto is_unix = !acceptor->unix_path().empty();
    [[maybe_unused]] const auto kind = is_unix ? "unix " :
        (secure ? "private " : "clear ");

    if (ec)
    {
        BC_ASSERT_MSG(!socket || socket->stopped(), "unexpected socket");
        LOGS("Failed to handshake " << kind
            << name_ << " connection, " << ec.message());
        return;
    }

    if (!enabled())
    {
        LOGS("Dropping " << kind
            << name_ << " connection (disabled).");
        socket->stop();
        return;
    }

    // Must drop without responding, otherwise count will overflow.
    if (channel_count_ >= options_.connections)
    {
        LOGS("Dropping " << kind
            << name_ << " connection [" << socket->endpoint()
            << "] (oversubscribed).");
        socket->stop();
        return;
    }

    if (!is_unix && !whitelisted(socket->address()))
    {
        LOGV("Dropping not whitelisted client [" << socket->endpoint() << "].");
        socket->stop();
        return;
    }

    if (!is_unix && blacklisted(socket->address()))
    {
        LOGV("Dropping blacklisted client [" << socket->endpoint() << "].");
        socket->stop();
        return;
    }

    if (!store(socket->address()))
    {
        LOGV("Dropping client [" << socket->endpoint() << "] (address limit).");
        socket->stop();
        return;
    }

    // Creates channel_xxxx cast as channel::ptr.
    const auto channel = create_channel(socket);

    BC_ASSERT(!is_zero(add1(channel_count_)));
    channel_count_ = ceilinged_add(channel_count_, one);
    network_.set_connections(service_, channel_count_);

    if (is_unix)
    {
        LOGS("Accepted unix " << name_ << " connection on binding ["
            << acceptor->unix_path() << "].");
    }
    else
    {
        LOGS("Accepted " << kind
            << name_ << " connection [" << channel->endpoint()
            << "] on binding [" << acceptor->local() << "].");
    }

    start_channel(channel,
        BIND(handle_channel_start, _1, channel),
        BIND(handle_channel_stop, _1, channel));
}

bool session_server::blacklisted(const config::address& address) const NOEXCEPT
{
    return network_settings().blacklisted(address);
}

bool session_server::whitelisted(const config::address& address) const NOEXCEPT
{
    return network_settings().whitelisted(address);
}

bool session_server::enabled() const NOEXCEPT
{
    return true;
}

// Count a connection against the address, false if the address is at limit.
bool session_server::store(const config::address& address) NOEXCEPT
{
    BC_ASSERT(stranded());

    const auto limit = options_.address_connections;
    if (is_zero(limit))
        return true;

    auto& count = addresses_[address.to_host()];
    if (count >= limit)
        return false;

    ++count;
    return true;
}

void session_server::unstore(const config::address& address) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (is_zero(options_.address_connections))
        return;

    const auto it = addresses_.find(address.to_host());
    if (is_one(it->second))
        addresses_.erase(it);
    else
        --it->second;
}

// Channel sequence.
// ----------------------------------------------------------------------------

// Some client types do not utilize a handshake, so default is bypassed.
void session_server::attach_handshake(const channel::ptr&,
    result_handler&&) NOEXCEPT
{
    BC_ASSERT(false);
}

// Handshake bypassed, channel remains paused until after protocol attach.
void session_server::do_attach_handshake(
    const channel::ptr& BC_DEBUG_ONLY(channel),
    const result_handler& handshake) NOEXCEPT
{
    BC_ASSERT_MSG(channel->stranded(), "channel strand");
    BC_ASSERT_MSG(!channel->held(), "gate held before handshake attach");
    handshake(error::success);
}

// Completion sequence.
// ----------------------------------------------------------------------------

void session_server::handle_channel_start(const code& LOG_ONLY(ec),
    const channel::ptr& LOG_ONLY(channel)) NOEXCEPT
{
    BC_ASSERT(stranded());
    LOGS("Inbound " << name_ << " channel start [" << channel->endpoint()
        << "] " << ec.message());
}

void session_server::handle_channel_stop(const code& LOG_ONLY(ec),
    const channel::ptr& channel) NOEXCEPT
{
    BC_ASSERT(stranded());
    LOGS("Inbound " << name_ << " channel stop [" << channel->endpoint()
        << "] " << ec.message());

    unstore(channel->address());

    BC_ASSERT(!is_zero(channel_count_));
    channel_count_ = floored_subtract(channel_count_, one);
    network_.set_connections(service_, channel_count_);
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
