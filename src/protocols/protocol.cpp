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
#include <bitcoin/network/protocols/protocol.hpp>

#include <bitcoin/network/channels/channels.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/net/net.hpp>
#include <bitcoin/network/sessions/sessions.hpp>

namespace libbitcoin {
namespace network {

#define CLASS protocol

using namespace system;
using namespace messages::peer;
using namespace std::placeholders;

// Protocols invoke channel stop for application layer protocol violations.
// Channels invoke channel stop for channel timeouts and communication failures.
protocol::protocol(const session::ptr& session,
    const channel::ptr& channel) NOEXCEPT
  : reporter(session->log),
    channel_(channel),
    session_(session)
{
}

protocol::~protocol() NOEXCEPT
{
    BC_ASSERT_MSG(stopped(), "protocol destruct before channel stop");
    if (!stopped()) { LOGF("~protocol is not stopped."); }
}

// Start/Stop.
// ----------------------------------------------------------------------------

void protocol::start() NOEXCEPT
{
    BC_ASSERT(stranded());
    started_ = true;
}

bool protocol::started() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return started_;
}

// Utility to test for failure code or stopped.
// Any failure code from send or receive handler implies channel::proxy stop. So
// use this to test entry into those handlers. Timer handlers use canceled().
bool protocol::stopped(const code& ec) const NOEXCEPT
{
    return channel_->stopped() || ec;
}

// Utility for timer handlers, as a timer may be canceled while not stopped.
bool protocol::canceled(const code& ec) NOEXCEPT
{
    if (stopped() || ec == error::operation_canceled)
        return true;

    if (ec)
    {
        stop(ec);
        return true;
    }

    return false;
}

// Called from stop subscription instead of stop (which would be a cycle).
void protocol::stopping(const code&) NOEXCEPT
{
    BC_ASSERT(stranded());
}

// Stop channel::proxy, which results in protocol stop handler invocation.
// Stop handler invokes stopping(ec), for protocol cleanup operations.
void protocol::stop(const code& ec) NOEXCEPT
{
    channel_->stop(ec);
}

// Hold the dispatch gate until resume.
void protocol::pause() NOEXCEPT
{
    BC_ASSERT(stranded());
    channel_->pause();
}

const channel::gate_t::ptr& protocol::gate() NOEXCEPT
{
    BC_ASSERT(stranded());
    return channel_->gate();
}

// Zero if timer expired.
size_t protocol::remaining() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return channel_->remaining();
}

// Properties.
// ----------------------------------------------------------------------------
// Public properties may be accessed outside strand, except during handshake
// protocol operation. Thread safety requires setters are never invoked outside
// of handshake protocol (start handler).

bool protocol::stranded() const NOEXCEPT
{
    return channel_->stranded();
}

config::endpoint protocol::opposite() const NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    return { channel_->endpoint() };
    BC_POP_WARNING()
}

const config::address& protocol::outbound() const NOEXCEPT
{
    return channel_->address();
}

config::endpoint protocol::binding() const NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    return { channel_->binding() };
    BC_POP_WARNING()
}

bool protocol::is_terminal(size_t slots) const NOEXCEPT
{
    const auto slot = channel_->slot();
    return slot != max_size_t && slot >= slots;
}

uint64_t protocol::nonce() const NOEXCEPT
{
    return channel_->nonce();
}

uint64_t protocol::sent() const NOEXCEPT
{
    return channel_->sent();
}

uint64_t protocol::received() const NOEXCEPT
{
    return channel_->received();
}

// The stamps are monotonic, so the wall time is derived from the elapsed.
static uint32_t to_unix(const steady_clock::time_point& stamp) NOEXCEPT
{
    const auto span = std::chrono::duration_cast<std::chrono::seconds>(
        steady_clock::now() - stamp);

    return floored_subtract(unix_time(),
        possible_narrow_sign_cast<uint32_t>(span.count()));
}

uint32_t protocol::created() const NOEXCEPT
{
    return to_unix(channel_->created());
}

uint32_t protocol::last_read() const NOEXCEPT
{
    return to_unix(channel_->last_read());
}

uint32_t protocol::last_write() const NOEXCEPT
{
    return to_unix(channel_->last_write());
}

const network::settings& protocol::network_settings() const NOEXCEPT
{
    return session_->network_settings();
}

uint64_t protocol::identifier() const NOEXCEPT
{
    return channel_->identifier();
}

// Send.
// ----------------------------------------------------------------------------
// Send (and receive) completion handlers invoked on channel strand.

// Send and receive failures logged by proxy, so no need to log here. Can be
// used as no-op handler for sends. Some protocols may create custom handlers to
// perform operations upon send completion.
void protocol::handle_send(const code&) NOEXCEPT
{
    BC_ASSERT(stranded());
}

} // namespace network
} // namespace libbitcoin
