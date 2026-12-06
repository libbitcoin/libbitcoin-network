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
#include <bitcoin/network/net/acceptor.hpp>

#include <atomic>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/net/socket.hpp>

namespace libbitcoin {
namespace network {

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

using namespace system;
using namespace std::placeholders;

// Construct.
// ----------------------------------------------------------------------------
// Calls stranded to protect acceptor member.

acceptor::acceptor(const logger& log, io::strand& strand,
    io::context& service, std::atomic_bool& suspended,
    parameters&& parameters) NOEXCEPT
  : reporter(log),
    tracker<acceptor>(log),
    strand_(strand),
    service_(service),
    suspended_(suspended),
    parameters_(std::move(parameters)),
    acceptor_(strand_)
{
}

acceptor::~acceptor() NOEXCEPT
{
    BC_ASSERT_MSG(stopped_, "acceptor is not stopped");
    if (!stopped_) { LOGF("~acceptor is not stopped."); }
}

// Start/stop.
// ----------------------------------------------------------------------------

code acceptor::start(const config::authority& local) NOEXCEPT
{
    return start(local.to_endpoint());
}

code acceptor::start_unix(const std::string& path) NOEXCEPT
{
    if (!stopped_)
        return error::operation_failed;

    code ec{};
    acceptor_.open_unix(ec);

    if (!ec)
        acceptor_.bind_unix(path, ec);

    if (!ec)
        acceptor_.listen(ec);

    if (!ec)
    {
        unix_path_ = path;
        stopped_ = false;
    }
    else
    {
        code ignore;
        acceptor_.close(ignore);
        unix_path_.clear();
    }

    return ec;
}

// protected
code acceptor::start(const io::endpoint& point) NOEXCEPT
{
    if (!stopped_)
        return error::operation_failed;

    code ec{};
    const auto ipv6 = point.address().is_v6();

    // Open the socket.
    acceptor_.open(io::tcp::of(point), ec);

    // An ipv6 socket cannot also accept IPv4 connections.
    if (!ec && ipv6)
        acceptor_.set_option(io::v6_only{ true }, ec);

    if (!ec)
        acceptor_.set_option(io::reuse_address{ true }, ec);

    if (!ec)
        acceptor_.bind(point, ec);

    if (!ec)
        acceptor_.listen(ec);

    if (!ec)
    {
        stopped_ = false;
    }
    else
    {
        code ignore;
        acceptor_.cancel(ignore);
    }

    return ec;
}

void acceptor::stop() NOEXCEPT
{
    BC_ASSERT(stranded());

    // Posts handle_accept to strand (if not already posted).
    code ignore;
    acceptor_.close(ignore);
    unix_path_.clear();
    stopped_ = true;
}

// Properties.
// ----------------------------------------------------------------------------

config::authority acceptor::local() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return { stopped_ ? system::ip::endpoint{} : acceptor_.local_endpoint() };
}

const std::string& acceptor::unix_path() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return unix_path_;
}

// protected
bool acceptor::stranded() const NOEXCEPT
{
    return strand_.running_in_this_thread();
}

// protected
bool acceptor::proxied() const NOEXCEPT
{
    return false;
}

// Methods.
// ----------------------------------------------------------------------------

void acceptor::accept(socket_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped_)
    {
        handler(error::service_stopped, nullptr);
        return;
    }

    if (suspended_.load())
    {
        handler(error::service_suspended, nullptr);
        return;
    }

    // Create the inbound socket.
    const auto socket = std::make_shared<network::socket>(log, service_,
        parameters_, proxied());

    // Posts handle_accept to acceptor's strand.
    // Establishes socket connection by waiting on socket.
    socket->accept(acceptor_,
        std::bind(&acceptor::handle_accept,
            shared_from_this(), _1, socket, std::move(handler)));
}

void acceptor::accept(result_handler&& accepted,
    socket_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (proxied())
    {
        accept(std::bind(&acceptor::handle_proxied,
            shared_from_this(), _1, _2, std::move(accepted),
                std::move(handler)));
        return;
    }

    if (stopped_)
    {
        accepted(error::service_stopped);
        return;
    }

    if (suspended_.load())
    {
        accepted(error::service_suspended);
        return;
    }

    // The inbound socket defers its handshake to the acceptor.
    const auto socket = emplace_shared<network::socket>(log, service_,
        parameters_, true);

    // Posts handle_connected to the acceptor's strand.
    socket->accept(acceptor_,
        std::bind(&acceptor::handle_connected,
            shared_from_this(), _1, socket, std::move(accepted),
            std::move(handler)));
}

// protected
void acceptor::handle_accept(const code& ec, const socket::ptr& socket,
    const socket_handler& handler) NOEXCEPT
{
    // Return from socket handshake (TLS) is socket-stranded.
    // Return from socket accept (no TLS) is acceptor (network) stranded.
    if (!stranded())
    {
        io::post(strand_,
            std::bind(&acceptor::do_handle_accept,
                shared_from_this(), ec, socket, handler));
        return;
    }

    do_handle_accept(ec, socket, handler);
}

// private
void acceptor::do_handle_accept(const code& ec, const socket::ptr& socket,
    const socket_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec)
    {
        socket->stop();
        handler(ec, nullptr);
        return;
    }

    if (suspended_.load())
    {
        socket->stop();
        handler(error::service_suspended, nullptr);
        return;
    }

    if (stopped_)
    {
        socket->stop();
        handler(error::service_stopped, nullptr);
        return;
    }

    // Successful accept.
    handler(error::success, socket);
}

// private
void acceptor::handle_proxied(const code& ec, const socket::ptr& socket,
    const result_handler& accepted, const socket_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    accepted(ec);
    if (!ec)
        handler(ec, socket);
}

// private
void acceptor::handle_connected(const code& ec, const socket::ptr& socket,
    const result_handler& accepted, const socket_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec)
    {
        socket->stop();
        accepted(ec);
        return;
    }

    if (suspended_.load())
    {
        socket->stop();
        accepted(error::service_suspended);
        return;
    }

    if (stopped_)
    {
        socket->stop();
        accepted(error::service_stopped);
        return;
    }

    accepted(error::success);
    socket->handshake(
        std::bind(&acceptor::handle_handshake,
            shared_from_this(), _1, socket, handler));
}

// private
void acceptor::handle_handshake(const code& ec, const socket::ptr& socket,
    const socket_handler& handler) NOEXCEPT
{
    io::post(strand_,
        std::bind(&acceptor::do_handle_accept,
            shared_from_this(), ec, socket, handler));
}

BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
