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
#ifndef LIBBITCOIN_NETWORK_CHANNELS_CHANNEL_UDP_HPP
#define LIBBITCOIN_NETWORK_CHANNELS_CHANNEL_UDP_HPP

#include <bitcoin/network/channels/channel.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/net/net.hpp>
#include <bitcoin/network/settings.hpp>

namespace libbitcoin {
namespace network {

/// Udp (datagram) channel, connected from start to stop.
/// Each send is one datagram, arriving datagrams are discarded, and transient
/// failures are message loss. Only a hard failure stops the channel.
class BCT_API channel_udp
  : public channel
{
public:
    typedef std::shared_ptr<channel_udp> ptr;
    using options_t = network::settings::udp_server;

    /// The largest datagram payload.
    static constexpr size_t maximum_datagram = max_uint16;

    channel_udp(const logger& log, const socket::ptr& socket,
        uint64_t identifier, const settings_t& settings,
        const options_t& options) NOEXCEPT;

    /// Send the payload as one datagram (handler invoked on channel strand).
    virtual void send(const system::chunk_cptr& payload,
        result_handler&& handler) NOEXCEPT;

    /// The code is a transient datagram failure (message loss).
    static bool transient(const code& ec) NOEXCEPT;

protected:
    /// Read and discard the next arriving datagram.
    void receive() NOEXCEPT override;

private:
    void handle_send(const code& ec, size_t bytes,
        const system::chunk_cptr& payload,
        const result_handler& handler) NOEXCEPT;
    void handle_receive(const code& ec, size_t bytes) NOEXCEPT;

    // This is protected by strand.
    system::data_chunk buffer_;
};

} // namespace network
} // namespace libbitcoin

#endif
