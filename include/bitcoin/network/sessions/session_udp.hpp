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
#ifndef LIBBITCOIN_NETWORK_SESSION_UDP_HPP
#define LIBBITCOIN_NETWORK_SESSION_UDP_HPP

#include <bitcoin/network/channels/channels.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/net/net.hpp>
#include <bitcoin/network/sessions/session.hpp>
#include <bitcoin/network/settings.hpp>

namespace libbitcoin {
namespace network {

class net;

/// Udp (datagram) service session, one channel per configured client, each
/// connected from start to stop. Nearly identical to session_manual (peer),
/// differing in transport, handshake and protocol attachment.
class BCT_API session_udp
  : public session
{
public:
    typedef std::shared_ptr<session_udp> ptr;
    using options_t = network::settings::udp_server;

    /// Connect to each configured client (call from network strand).
    void start(result_handler&& handler) NOEXCEPT override;

protected:
    /// Construct an instance (network should be started).
    session_udp(net& network, uint64_t identifier,
        const options_t& options) NOEXCEPT;

    /// Connect cycle.
    /// -----------------------------------------------------------------------

    /// Start or restart the client connection (called from start).
    virtual void start_connect(const code& ec, const config::endpoint& client,
        const connector::ptr& connector) NOEXCEPT;

    /// Channel sequence.
    /// -----------------------------------------------------------------------

    /// Default no-op implementation of client-server handshake protocol.
    void attach_handshake(const channel::ptr& channel,
        result_handler&& handler) NOEXCEPT override;

    /// Default no-op implementation of client-server handshake protocol.
    void do_attach_handshake(const channel::ptr& channel,
        const result_handler& handshake) NOEXCEPT override;

private:
    void handle_started(const code& ec,
        const result_handler& handler) NOEXCEPT;
    void handle_connect(const code& ec, const socket::ptr& socket,
        const config::endpoint& client,
        const connector::ptr& connector) NOEXCEPT;

    // Completion sequence.
    void handle_channel_start(const code& ec,
        const channel::ptr& channel) NOEXCEPT;
    void handle_channel_stop(const code& ec, const channel::ptr& channel,
        const config::endpoint& client,
        const connector::ptr& connector) NOEXCEPT;

    // These are thread safe.
    const options_t& options_;
    const std::string& name_;
};

} // namespace network
} // namespace libbitcoin

#endif
