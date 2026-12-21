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
#include <bitcoin/network/log/reasons.hpp>

#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace reasons {

constexpr std::array<std::string_view, add1(reason::other)> names
{
    "peer_disconnect",
    "service_stopped",
    "timeout",
    "protocol_violation",
    "version",
    "connect",
    "other_network",

    "slow",
    "stalled",
    "exhausted",
    "other_node",

    "consensus",
    "store",
    "other"
};

static_assert(names.back() == "other");

static reason to_network_reason(error::error_t value) NOEXCEPT
{
    switch (value)
    {
        case error::peer_disconnect:
        case error::bad_stream:
            return reason::peer_disconnect;
        case error::service_stopped:
        case error::service_suspended:
        case error::channel_stopped:
        case error::operation_canceled:
        case error::subscriber_stopped:
        case error::desubscribed:
            return reason::service_stopped;
        case error::channel_timeout:
        case error::channel_inactive:
        case error::channel_expired:
        case error::operation_timeout:
            return reason::timeout;
        case error::protocol_violation:
        case error::invalid_heading:
        case error::invalid_magic:
        case error::oversized_payload:
        case error::invalid_checksum:
        case error::invalid_message:
        case error::unknown_message:
            return reason::protocol_violation;
        case error::peer_unsupported:
        case error::peer_insufficient:
        case error::peer_insufficient_services:
        case error::peer_timestamp:
            return reason::version;
        case error::connect_failed:
        case error::net_unreachable:
        case error::host_unreachable:
        case error::connection_refused:
        case error::resolve_failed:
        case error::address_in_use:
        case error::address_blocked:
        case error::oversubscribed:
            return reason::connect;
        default:
            return reason::other_network;
    }
}

reason to_reason(const code& ec) NOEXCEPT
{
    namespace chain = system::error;

    if (error::error_category::contains(ec))
        return to_network_reason(static_cast<error::error_t>(ec.value()));

    if (chain::block_error_category::contains(ec) ||
        chain::transaction_error_category::contains(ec) ||
        chain::script_error_category::contains(ec) ||
        chain::op_error_category::contains(ec))
        return reason::consensus;

    return reason::other;
}

std::string_view to_string(reason value) NOEXCEPT
{
    BC_ASSERT(value <= reason::other);
    return names[value];
}

} // namespace reasons
} // namespace network
} // namespace libbitcoin
