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
#include <bitcoin/network/log/log.hpp>

namespace libbitcoin {
namespace network {

using namespace std::placeholders;

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// Accept.
// ----------------------------------------------------------------------------
// Closure of acceptor, not socket, releases async_accept handler. Socket not
// guarded during async_accept. Required so acceptor may be guarded from its own
// strand while preserving hiding of socket internals. Makes concurrent calls
// unsafe, however only acceptor (a socket factory) requires access to socket.
// network::acceptor both invokes this call in network strand and initializes
// io::acceptor with network strand. So call to acceptor.async_accept invokes
// its handler on that strand as well.

void socket::accept(io::acceptor& acceptor,
    result_handler&& handler) NOEXCEPT
{
    BC_ASSERT_MSG(!get_base().is_open(), "accept on open socket");
    // Dispatches on the acceptor's strand (which should be network).
    acceptor.async_accept(get_base(),
        std::bind(&socket::handle_accept,
            shared_from_this(), _1, handler));
}

void socket::handle_accept(code ec,
    const result_handler& handler) NOEXCEPT
{
    // Running in acceptor (not socket) execution context.
    // socket_ and endpoint_ not guarded here, see comments on accept.

    if (ec == error::operation_canceled)
    {
        handler(error::operation_canceled);
        return;
    }

    if (ec)
    {
        if (ec == error::unknown) logx("accept", ec);
        handler(ec);
        return;
    }

    endpoint_ = { get_base().remote_endpoint(ec) };
    address_ = endpoint_;

    if (ec)
    {
        if (ec == error::unknown) logx("remote", ec);
        handler(ec);
        return;
    }

    code ignore{};
    binding_ = { get_base().local_endpoint(ignore) };

    // Defer handshake to the acceptor when connection is proxied.
    if (proxied_)
    {
        handler(error::success);
        return;
    }

    // Not in socket strand.
    do_handshake(handler);
}

// Connect.
// ----------------------------------------------------------------------------

void socket::connect(const io::endpoints& range,
    result_handler&& handler) NOEXCEPT
{
    io::post(strand_,
        std::bind(&socket::do_connect,
            shared_from_this(), range, std::move(handler)));
}

void socket::do_connect(const io::endpoints& range,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());
    BC_ASSERT_MSG(!websocket(), "socket is upgraded");
    BC_ASSERT_MSG(!get_base().is_open(), "connect on open socket");

    if (!bind_.address().is_unspecified() || datagram())
    {
        do_connect_one(range, zero, handler);
        return;
    }

    // Establishes a socket connection by trying each endpoint in sequence.
    io::async_connect(get_base(), range,
        std::bind(&socket::handle_connect,
            shared_from_this(), _1, _2, handler));
}

// Range connect closes socket before each attempt, discarding binding and
// protocol, so bound endpoints (of bound family) and udp endpoints are
// attempted singly.
void socket::do_connect_one(const io::endpoints& range, size_t index,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    index = next_one(range, index);
    if (index == range.size())
    {
        handler(error::resolve_failed);
        return;
    }

    const auto peer = *std::next(range.begin(), index);
    auto& base = get_base();
    const auto bound = !bind_.address().is_unspecified();
    code ec{};
    base.close(ec);

    if (datagram())
        base.open(io::udp::of(peer), ec);
    else
        base.open(io::tcp::of(peer), ec);

    if (!ec && bound)
        base.bind(bind_, ec);

    if (ec)
    {
        if (ec == error::unknown) logx("bind", ec);
        handler(ec);
        return;
    }

    base.async_connect(peer,
        std::bind(&socket::handle_connect_one,
            shared_from_this(), _1, range, add1(index), peer, handler));
}

void socket::handle_connect_one(const code& ec,
    const io::endpoints& range, size_t next, const io::endpoint& peer,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec && ec != error::operation_canceled && !stopped_.load() &&
        next_one(range, next) != range.size())
    {
        do_connect_one(range, next, handler);
        return;
    }

    handle_connect(ec, peer, handler);
}

// private
// The next endpoint, of the bound family if bound.
size_t socket::next_one(const io::endpoints& range,
    size_t index) const NOEXCEPT
{
    if (bind_.address().is_unspecified())
        return index;

    const auto v4 = bind_.address().is_v4();
    for (auto it = std::next(range.begin(), index); it != range.end();
        ++it, ++index)
        if (it->address().is_v4() == v4)
            break;

    return index;
}

void socket::handle_connect(const code& ec, const io::endpoint& peer,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Endpoint is intended target, address is resolved peer. Address dial
    // retains its metadata, proxied peer is local binding of proxy server, and
    // is set by its handshake.
    if (!proxied_ && !address_)
        address_ = { peer };

    if (ec == error::operation_canceled)
    {
        handler(error::operation_canceled);
        return;
    }

    if (ec)
    {
        if (ec == error::unknown) logx("connect", ec);
        handler(ec);
        return;
    }

    code ignore{};
    binding_ = { get_base().local_endpoint(ignore) };

    // Defer handshake to the connector when connection is proxied.
    if (proxied_)
    {
        handler(error::success);
        return;
    }

    // In socket strand.
    do_handshake(handler);
}

// Handshake (accept & connect).
// ----------------------------------------------------------------------------

void socket::handshake(result_handler&& handler) NOEXCEPT
{
    io::dispatch(strand_,
        std::bind(&socket::do_handshake,
            shared_from_this(), std::move(handler)));
}

// Invokes handler on acceptor (network) or connector (socket) strand.
void socket::do_handshake(const result_handler& handler) NOEXCEPT
{
    ////BC_ASSERT(stranded());

    code ignore{};
    if (!datagram())
        get_base().set_option(io::no_delay{ true }, ignore);

    if (!inbound_ || is_zero(timer_->timeout().count()) ||
        std::holds_alternative<std::monostate>(context_))
    {
        do_upgrade(handler);
        return;
    }

    timer_->start(std::bind(&socket::handle_handshake_timer,
        shared_from_this(), _1));

    do_upgrade(std::bind(&socket::handle_handshaked,
        shared_from_this(), _1, handler));
}

// private
void socket::handle_handshaked(const code& ec,
    const result_handler& handler) NOEXCEPT
{
    handshaked_ = true;
    timer_->stop();
    handler(ec);
}

// private
// Socket stop cancels pending handshake, which completes handler.
void socket::handle_handshake_timer(const code& ec) NOEXCEPT
{
    if (!ec && !handshaked_)
        stop();
}

// private
void socket::do_upgrade(const result_handler& handler) NOEXCEPT
{
    if (std::holds_alternative<cref<p2ps::context>>(context_))
    {
        // The accepted peer is detected as v1 or v2 before upgrade.
        if (inbound_)
        {
            io::async_read(get_base(),
                detection_.prepare(p2ps::stream::detection_size),
                std::bind(&socket::handle_detection,
                    shared_from_this(), _1, handler));
            return;
        }

        // Extract to temporary to avoid dangling reference after destruction.
        auto socket = std::move(get_base());

        // P2PS (bip324) context is applied to the socket.
        socket_.emplace<p2ps::stream>(std::move(socket),
            std::get<cref<p2ps::context>>(context_).get());

        // Posts handler to socket strand.
        get_p2ps().async_handshake(
            std::bind(&socket::handle_encrypted_handshake,
                shared_from_this(), _1, handler));
        return;
    }

    if (std::holds_alternative<cref<zmtp::context>>(context_))
    {
        // Extract to temporary to avoid dangling reference after destruction.
        auto socket = std::move(get_base());

        // ZMTP (native) context is applied to the socket.
        auto& stream = socket_.emplace<zmtp::stream>(std::move(socket),
            std::get<cref<zmtp::context>>(context_).get(), role_);

        // Posts handler to socket strand.
        stream.async_handshake(inbound_,
            std::bind(&socket::handle_publisher_handshake,
                shared_from_this(), _1, handler));
        return;
    }

    if (std::holds_alternative<cref<tls::context>>(context_))
    {
        // Extract to temporary to avoid dangling reference after destruction.
        auto socket = std::move(get_base());

        // TLS context applied to socket, inbound side serving.
        auto& stream = socket_.emplace<tls::stream>(std::move(socket),
            std::get<cref<tls::context>>(context_).get(), inbound_);

        // Posts handler to socket strand.
        stream.async_handshake(
            std::bind(&socket::handle_handshake,
                shared_from_this(), _1, handler));
        return;
    }

    if (std::holds_alternative<settings::tls_noise>(context_))
    {
        // The accepted client is detected as tls or noise before upgrade.
        if (!inbound_)
        {
            handler(error::operation_failed);
            return;
        }

        io::async_read(get_base(),
            detection_.prepare(tls::stream::detection_size),
            std::bind(&socket::handle_secure_detection,
                shared_from_this(), _1, handler));
        return;
    }

    if (std::holds_alternative<cref<noise::context>>(context_))
    {
        // Extract to temporary to avoid dangling reference after destruction.
        auto socket = std::move(get_base());

        // Noise context applied to socket, inbound side responding.
        auto& stream = inbound_ ?
            socket_.emplace<noise::stream>(std::move(socket),
                std::get<cref<noise::context>>(context_).get()) :
            socket_.emplace<noise::stream>(std::move(socket));

        // Posts handler to socket strand.
        stream.async_handshake(
            std::bind(&socket::handle_handshake,
                shared_from_this(), _1, handler));
        return;
    }

    handler(error::success);
}

// Invoked on the socket strand.
void socket::handle_detection(const code& ec,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec)
    {
        if (ec == error::unknown) logx("detection", ec);
        handler(ec);
        return;
    }

    using namespace system;
    constexpr auto size = p2ps::stream::detection_size;

    detection_.commit(size);
    const auto& context = std::get<cref<p2ps::context>>(context_).get();
    const auto data = pointer_cast<const uint8_t>(detection_.data().data());
    const std::span<const uint8_t> prefix{ data, size };

    // A v1 peer is served without upgrade, the buffer retains the prefix.
    if (p2ps::stream::detected_v1(prefix, context.identifier))
    {
        handler(error::success);
        return;
    }

    // The prefix is consumed by the upgrade (a partial peer key).
    data_chunk key{ prefix.begin(), prefix.end() };
    detection_.consume(size);

    // Extract to temporary to avoid dangling reference after destruction.
    auto socket = std::move(get_base());

    // P2PS (bip324) context is applied to the socket.
    socket_.emplace<p2ps::stream>(std::move(socket), context);

    // Posts handler to socket strand.
    get_p2ps().async_handshake(std::move(key),
        std::bind(&socket::handle_encrypted_handshake,
            shared_from_this(), _1, handler));
}

// Invoked on the socket strand.
void socket::handle_secure_detection(const code& ec,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec)
    {
        if (ec == error::unknown) logx("secure detection", ec);
        handler(ec);
        return;
    }

    using namespace system;
    constexpr auto size = tls::stream::detection_size;

    // The prefix is consumed by the upgrade (start of client hello or act1).
    detection_.commit(size);
    const auto data = pointer_cast<const uint8_t>(detection_.data().data());
    const data_chunk prefix{ data, std::next(data, size) };
    detection_.consume(size);

    // Extract to temporary to avoid dangling reference after destruction.
    const auto& contexts = std::get<settings::tls_noise>(context_);
    auto socket = std::move(get_base());

    if (tls::stream::detected_hello(prefix))
    {
        auto& stream = socket_.emplace<tls::stream>(std::move(socket),
            contexts.tls_context.get(), true);

        stream.async_handshake(prefix,
            std::bind(&socket::handle_handshake,
                shared_from_this(), _1, handler));
        return;
    }

    auto& stream = socket_.emplace<noise::stream>(std::move(socket),
        contexts.noise_context.get());

    stream.async_handshake(prefix,
        std::bind(&socket::handle_handshake,
            shared_from_this(), _1, handler));
}

void socket::handle_encrypted_handshake(const code& ec,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec == error::operation_canceled)
    {
        handler(error::operation_canceled);
        return;
    }

    if (ec == error::unknown) logx("encrypted handshake", ec);
    handler(ec);
}

void socket::handle_publisher_handshake(const code& ec,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec == error::operation_canceled)
    {
        handler(error::operation_canceled);
        return;
    }

    if (ec == error::unknown) logx("publisher handshake", ec);
    handler(ec);
}

void socket::handle_handshake(const code& ec,
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec == error::operation_canceled)
    {
        handler(error::operation_canceled);
        return;
    }

    if (ec == error::unknown) logx("handshake", ec);
    handler(ec);
}

BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
