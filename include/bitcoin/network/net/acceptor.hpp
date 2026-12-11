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
#ifndef LIBBITCOIN_NETWORK_NET_ACCEPTOR_HPP
#define LIBBITCOIN_NETWORK_NET_ACCEPTOR_HPP

#include <atomic>
#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/net/socket.hpp>
#include <bitcoin/network/settings.hpp>

namespace libbitcoin {
namespace network {

/// Not thread safe, virtual.
/// Create inbound socket connections.
/// Stop is thread safe and idempotent, may be called multiple times.
class BCT_API acceptor
  : public enable_shared_from_base<acceptor>, public reporter,
    protected tracker<acceptor>
{
public:
    typedef std::shared_ptr<acceptor> ptr;
    using parameters = socket::parameters;

    DELETE_COPY_MOVE(acceptor);

    /// Construct.
    /// -----------------------------------------------------------------------

    /// Construct an instance.
    acceptor(const logger& log, io::strand& strand, io::context& service,
        std::atomic_bool& suspended, parameters&& parameters) NOEXCEPT;

    /// Asserts/logs stopped.
    virtual ~acceptor() NOEXCEPT;

    /// Start/stop.
    /// -----------------------------------------------------------------------
    /// Starts return operation_failed if not stopped.

    /// Start the listener on the specified ip address and port (call once).
    virtual code start(const config::authority& local) NOEXCEPT;

    /// Start the listener on the specified Unix domain socket path (call once).
    virtual code start_unix(const std::string& path) NOEXCEPT;

    /// Cancel work (idempotent), handler signals completion.
    virtual void stop() NOEXCEPT;

    /// Properties.
    /// -----------------------------------------------------------------------

    /// The local endpoint to which this acceptor is bound (requires strand).
    virtual config::authority local() const NOEXCEPT;

    /// The bound Unix domain socket path, empty if not a Unix acceptor.
    virtual const std::string& unix_path() const NOEXCEPT;

    /// Methods.
    /// -----------------------------------------------------------------------
    /// Subsequent accepts may only be attempted following handler invocation.
    /// Socket parameter is nullptr unless success returned.

    /// Accept next connection available until stop.
    virtual void accept(socket_handler&& handler) NOEXCEPT;

    /// Accept next connection available until stop, handshake to handler.
    virtual void accept(result_handler&& accepted,
        socket_handler&& handler) NOEXCEPT;

protected:
    /// Start listening on the endpoint.
    virtual code start(const io::endpoint& point) NOEXCEPT;

    /// Override to inform socket construction.
    virtual bool proxied() const NOEXCEPT;

    /// Running in the strand.
    bool stranded() const NOEXCEPT;

    // These are thread safe.
    io::strand& strand_;
    io::context& service_;
    std::atomic_bool& suspended_;
    const parameters parameters_;

    /// Handler, overridable for proxied acceptor.
    virtual void handle_accept(const code& ec, const socket::ptr& socket,
        const socket_handler& handler) NOEXCEPT;

    // These are protected by strand.
    io::acceptor acceptor_;
    std::string unix_path_{};
    bool stopped_{ true };

private:
    void do_handle_accept(const code& ec, const socket::ptr& socket,
        const socket_handler& handler) NOEXCEPT;
    void handle_proxied(const code& ec, const socket::ptr& socket,
        const result_handler& accepted,
        const socket_handler& handler) NOEXCEPT;
    void handle_connected(const code& ec, const socket::ptr& socket,
        const result_handler& accepted,
        const socket_handler& handler) NOEXCEPT;
    void handle_handshake(const code& ec, const socket::ptr& socket,
        const socket_handler& handler) NOEXCEPT;
};

} // namespace network
} // namespace libbitcoin

#endif
