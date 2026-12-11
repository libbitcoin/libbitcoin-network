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
#include <bitcoin/network/channels/channel_udp.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>

namespace libbitcoin {
namespace network {

#define CLASS channel_udp

using namespace system;
using namespace std::placeholders;

// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

channel_udp::channel_udp(const logger& log, const socket::ptr& socket,
    uint64_t identifier, const settings_t& settings,
    const options_t& options) NOEXCEPT
  : channel(log, socket, identifier, settings, options),
    buffer_(maximum_datagram)
{
}

// Send.
// ----------------------------------------------------------------------------

void channel_udp::send(const chunk_cptr& payload,
    result_handler&& handler) NOEXCEPT
{
    write_datagram({ payload->data(), payload->size() },
        std::bind(&channel_udp::handle_send,
            shared_from_base<channel_udp>(), _1, _2, payload,
                std::move(handler)));
}

void channel_udp::handle_send(const code& ec, size_t,
    const chunk_cptr&, const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec && !transient(ec) && !stopped())
    {
        LOGF("Datagram send failure [" << endpoint() << "] " << ec.message());
        stop(ec);
    }

    handler(ec);
}

// Receive.
// ----------------------------------------------------------------------------

void channel_udp::receive() NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped())
        return;

    read_datagram({ buffer_.data(), buffer_.size() },
        std::bind(&channel_udp::handle_receive,
            shared_from_base<channel_udp>(), _1, _2));
}

// A held channel is read again upon its resume.
void channel_udp::handle_receive(const code& ec, size_t) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped())
        return;

    if (ec && !transient(ec))
    {
        LOGF("Datagram receive failure [" << endpoint() << "] "
            << ec.message());
        stop(ec);
        return;
    }

    if (!held())
        receive();
}

// Properties.
// ----------------------------------------------------------------------------

// Unreachable destinations are reported by icmp on a later send or receive.
bool channel_udp::transient(const code& ec) NOEXCEPT
{
    return ec == error::connection_refused
        || ec == error::host_unreachable
        || ec == error::net_unreachable
        || ec == error::peer_disconnect
        || ec == error::would_block
        || ec == error::insufficient_buffer;
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
