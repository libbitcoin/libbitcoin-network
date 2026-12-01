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
#ifndef LIBBITCOIN_NETWORK_LOG_REASONS_HPP
#define LIBBITCOIN_NETWORK_LOG_REASONS_HPP

#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace reasons {

/// Published reasons of a channel closure, grouping closure codes.
enum reason : uint8_t
{
    /// Network codes.
    peer_disconnect,
    service_stopped,
    timeout,
    protocol_violation,
    version,
    connect,
    other_network,

    /// Node codes (mapped by node).
    slow,
    stalled,
    exhausted,
    other_node,

    /// Other categories.
    consensus,
    store,
    other
};

/// The reason of a closure code of a category above network, otherwise other.
using mapper = reason(*)(const code& ec) NOEXCEPT;

/// The reason of a network or consensus closure code, otherwise other.
BCT_API reason to_reason(const code& ec) NOEXCEPT;

/// The name of the reason.
BCT_API std::string_view to_string(reason value) NOEXCEPT;

} // namespace reasons
} // namespace network
} // namespace libbitcoin

#endif
