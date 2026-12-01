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
#ifndef LIBBITCOIN_NETWORK_PROTOCOL_PEER_HPP
#define LIBBITCOIN_NETWORK_PROTOCOL_PEER_HPP

#include <bitcoin/network/channels/channels.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/net/net.hpp>
#include <bitcoin/network/protocols/protocol.hpp>
#include <bitcoin/network/sessions/sessions.hpp>
#include <bitcoin/network/settings.hpp>

namespace libbitcoin {
namespace network {

class BCT_API protocol_peer
  : public protocol
{
public:
    typedef std::shared_ptr<protocol_peer> ptr;
    using channel_t = channel_peer;
    using counters = channel_t::counters;
    using options_t = channel_t::options_t;

protected:
    /// Construct an instance.
    /// -----------------------------------------------------------------------
    protocol_peer(const session::ptr& session,
        const channel::ptr& channel) NOEXCEPT;

    /// Forwards to channel::send.
    DECLARE_SEND()

    /// Forwards to channel::notify.
    DECLARE_NOTIFY()

    DECLARE_SUBSCRIBE_CHANNEL()

    /// Properties.
    /// -----------------------------------------------------------------------

    /// The channel was upgraded to encrypted transport (bip324).
    virtual bool encrypted() const NOEXCEPT;

    /// The start height (for version message).
    virtual size_t start_height() const NOEXCEPT;

    /// The protocol version of the peer.
    virtual messages::peer::version::cptr peer_version() const NOEXCEPT;

    /// Set protocol version of the peer (set only during handshake).
    virtual void set_peer_version(const messages::peer::version::cptr& value) NOEXCEPT;

    /// The negotiated protocol version.
    virtual uint32_t negotiated_version() const NOEXCEPT;

    /// Set negotiated protocol version (set only during handshake).
    virtual void set_negotiated_version(uint32_t value) NOEXCEPT;

    /// The peer accepts address v2 (bip155).
    virtual bool wants_address_v2() const NOEXCEPT;

    /// Set that the peer accepts address v2 (set only during handshake).
    virtual void set_wants_address_v2() NOEXCEPT;

    /// The peer signaled compact blocks version 2, and high bandwidth.
    virtual bool accepts_compact_blocks() const NOEXCEPT;
    virtual bool wants_compact_blocks() const NOEXCEPT;

    /// Set the peer's compact blocks signal (version protocol only).
    virtual void set_compact_blocks(bool high_bandwidth) NOEXCEPT;

    /// The peer signaled witness tx id relay (bip339).
    virtual bool wants_witness_tx() const NOEXCEPT;

    /// Set that the peer signaled witness tx id relay (version protocol only).
    virtual void set_wants_witness_tx() NOEXCEPT;

    /// Advertised addresses with own services and current timestamp.
    virtual messages::peer::address selfs() const NOEXCEPT;

    /// Bytes sent to the peer of each registered message.
    virtual counters sent_by_message() const NOEXCEPT;

    /// Bytes received from the peer of each registered message.
    virtual counters received_by_message() const NOEXCEPT;

    /// Messages sent to the peer of each registered message.
    virtual counters messages_sent() const NOEXCEPT;

    /// Messages received from the peer of each registered message.
    virtual counters messages_received() const NOEXCEPT;

    /// Round trip time of the last ping, zero if none completed.
    virtual steady_clock::duration ping_time() const NOEXCEPT;

    /// Least round trip time of any ping, zero if none completed.
    virtual steady_clock::duration minimum_ping_time() const NOEXCEPT;

    /// Elapsed time of the outstanding ping, zero if none outstanding.
    virtual steady_clock::duration pending_ping_time() const NOEXCEPT;

    /// Stamp the outstanding ping, and time it out upon its pong.
    virtual void set_ping() NOEXCEPT;
    virtual void set_pong() NOEXCEPT;

    /// Least fee rate of a transaction announced to the peer (bip133).
    virtual uint64_t minimum_fee() const NOEXCEPT;
    virtual void set_minimum_fee(uint64_t value) NOEXCEPT;

    /// Addresses.
    /// -----------------------------------------------------------------------

    /// Number of entries in the address pool.
    virtual size_t address_count() const NOEXCEPT;

    /// Fetch a set of peer addresses from the address pool.
    virtual void fetch(address_handler&& handler) NOEXCEPT;

    /// Save a set of peer addresses to the address pool.
    virtual void save(const address_cptr& message,
        count_handler&& handler) NOEXCEPT;

private:
    void handle_fetch(const code& ec, const address_cptr& message,
        const address_handler& handler) NOEXCEPT;
    void handle_save(const code& ec, size_t accepted,
        const count_handler& handler) NOEXCEPT;

    // Mostly thread safe, and used in thread safe manner.
    // pause/resume/paused/attach not invoked, setters limited to handshake.
    const channel_peer::ptr channel_;

    // This is thread safe.
    const session_peer::ptr session_;
};

} // namespace network
} // namespace libbitcoin

#endif
