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
#ifndef LIBBITCOIN_NETWORK_PROTOCOL_SEED_209_HPP
#define LIBBITCOIN_NETWORK_PROTOCOL_SEED_209_HPP

#include <bitcoin/network/channels/channels.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/net/net.hpp>
#include <bitcoin/network/protocols/protocol_peer.hpp>
#include <bitcoin/network/sessions/sessions.hpp>

namespace libbitcoin {
namespace network {

class BCT_API protocol_seed_209
  : public protocol_peer, protected tracker<protocol_seed_209>
{
public:
    typedef std::shared_ptr<protocol_seed_209> ptr;

    protocol_seed_209(const session::ptr& session,
        const channel::ptr& channel) NOEXCEPT;

    /// Perform seeding, stops channel on completion (requires strand).
    void start() NOEXCEPT override;

    /// Capture stop subscription to clear timer.
    void stopping(const code& ec) NOEXCEPT override;

protected:
    virtual void subscribe_address() NOEXCEPT;
    virtual void send_addresses(
        const messages::peer::address& message) NOEXCEPT;

    virtual bool complete() const NOEXCEPT;
    virtual void handle_timer(const code& ec) NOEXCEPT;

    virtual messages::peer::address::cptr filter(
        const messages::peer::address_items& message) const NOEXCEPT;

    virtual void handle_send_get_address(const code& ec) NOEXCEPT;
    virtual bool handle_receive_address(const code& ec,
        const messages::peer::address::cptr& address) NOEXCEPT;
    virtual void handle_save_addresses(const code& ec,
        size_t accepted, size_t end_size, size_t start_size,
        bool reply) NOEXCEPT;

    virtual bool handle_receive_get_address(const code& ec,
        const messages::peer::get_address::cptr& message) NOEXCEPT;
    virtual void handle_send_address(const code& ec) NOEXCEPT;

private:
    // These are protected by the strand.
    ////bool sent_address_{};
    bool sent_get_address_{};
    bool received_address_{};
    bool first_{ true };
    deadline::ptr timer_;
};

} // namespace network
} // namespace libbitcoin

#endif
