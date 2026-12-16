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
#include <bitcoin/network/net/socket.hpp>

#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

using namespace system;
using namespace std::placeholders;

constexpr size_t drain_size = 1024;

// The socket does not (must not) stop itself.

// Stop (async).
// ----------------------------------------------------------------------------
// Hard stop (no graceful websocket/tls closure).

void socket::stop() NOEXCEPT
{
    // Stop flag accelerates work stoppage, as it does not wait on strand.
    if (stopped_.exchange(true) && !lazy_.exchange(false))
        return;

    // Stop is posted to strand to protect the socket.
    io::post(strand_,
        std::bind(&socket::do_stop, shared_from_this()));
}

// private
void socket::do_stop() NOEXCEPT
{
    BC_ASSERT(stranded());

    watch_->stop();
    timer_->stop();

    code ignore{};
    auto& layer = get_base();
    layer.cancel(ignore);
    layer.shutdown(io::socket::shutdown_type::both, ignore);
    layer.close(ignore);
}

// Stop (lazy).
// ----------------------------------------------------------------------------
// Lazy stop (graceful websocket/tls closure).

void socket::lazy_stop() NOEXCEPT
{
    // Stop flag accelerates work stoppage, as it does not wait on strand.
    if (stopped_.exchange(true))
        return;

    lazy_.store(true);

    // Async stop is dispatched to strand to protect the socket.
    io::dispatch(strand_,
        std::bind(&socket::do_lazy_stop, shared_from_this()));
}

// private
void socket::do_lazy_stop() NOEXCEPT
{
    BC_ASSERT(stranded());

    // The peer is not required to answer a close, so the wait is bounded.
    if (is_zero(timer_->timeout().count()))
    {
        do_stop();
        return;
    }

    timer_->start(std::bind(&socket::handle_lazy_timer,
        shared_from_this(), _1));

    // Held writes have completed, so they precede the close.
    hold_ = false;
    if (holding())
    {
        release(std::bind(&socket::do_ws_stop, shared_from_this()));
        return;
    }

    do_ws_stop();
}

// private
// Socket stop cancels pending close, which completes its handler.
void socket::handle_lazy_timer(const code& ec) NOEXCEPT
{
    if (!ec)
        stop();
}

// private
void socket::do_ws_stop() NOEXCEPT
{
    BC_ASSERT(stranded());
    if (!websocket())
    {
        do_tls_stop();
        return;
    }

    // A close already sent (answering the peer) is not repeated.
    if (ws_closing_)
    {
        do_tls_stop();
        return;
    }

    ws_closing_ = true;
    ws_send(ws::opcode::close, ws::close_payload(ws::close_code::normal),
        std::bind(&socket::handle_ws_close, shared_from_this(), _1));
}

// private
void socket::handle_ws_close(const code& ec) NOEXCEPT
{
    BC_ASSERT(stranded());
    if (ec && ec != error::peer_disconnect && ec != error::channel_stopped)
    {
        LOGX("Websocket close [" << endpoint() << "] " << ec.message());
    }

    do_tls_stop();
}

// private
void socket::do_tls_stop() NOEXCEPT
{
    BC_ASSERT(stranded());
    if (!secure())
    {
        do_linger();
        return;
    }

    get_tls().async_shutdown(
        std::bind(&socket::handle_tls_close,
            shared_from_this(), _1));
}

// private
void socket::handle_tls_close(const code& ec) NOEXCEPT
{
    BC_ASSERT(stranded());
    if (ec && ec != error::peer_disconnect && ec != error::operation_canceled)
        logx("tls_stop", ec);

    do_linger();
}

// private
// Lingering close (rfc9112 9.6): send closed and receive drained to peer's
// close, so unread bytes do not reset connection under response.
void socket::do_linger() NOEXCEPT
{
    BC_ASSERT(stranded());

    code ignore{};
    auto& layer = get_base();
    layer.cancel(ignore);
    layer.shutdown(io::socket::shutdown_type::send, ignore);
    do_drain(emplace_shared<data_chunk>(drain_size));
}

// private
void socket::do_drain(const chunk_ptr& sink) NOEXCEPT
{
    BC_ASSERT(stranded());

    get_base().async_read_some(io::buffer(*sink),
        std::bind(&socket::handle_drain,
            shared_from_this(), _1, sink));
}

// private
void socket::handle_drain(const code& ec,
    const chunk_ptr& sink) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec)
    {
        do_stop();
        return;
    }

    do_drain(sink);
}

BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
