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
#ifndef LIBBITCOIN_NETWORK_CONFIG_UTILITIES_HPP
#define LIBBITCOIN_NETWORK_CONFIG_UTILITIES_HPP

#include <optional>
#include <bitcoin/network/config/endpoint.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/messages.hpp>

namespace libbitcoin {
namespace network {
namespace config {

/// Not denormalizing.
BCT_API messages::peer::ip_address to_address(
    const system::ip::address& ip) NOEXCEPT;
BCT_API system::ip::address from_address(
    const messages::peer::ip_address& address) NOEXCEPT;

/// Get ascii lowered host:port form, with default substitution.
BCT_API std::string to_normal_host(const std::string& host,
    uint16_t default_port) NOEXCEPT;

/// Get ascii lowered host:port form of a url, with default substitution.
BCT_API std::string to_normal_origin(const std::string& origin,
    uint16_t default_port) NOEXCEPT;

/// Names contain the lowered host:port (with default substitution) or host.
BCT_API bool contains_host(const system::string_list& names,
    const std::string& host, uint16_t default_port) NOEXCEPT;

/// Names contain the lowered url host:port (with default substitution) or host.
BCT_API bool contains_origin(const system::string_list& names,
    const std::string& origin, uint16_t default_port) NOEXCEPT;

/// The agent with each byte other than visible ascii replaced by '*'.
BCT_API std::string escape_agent(const std::string& agent) NOEXCEPT;

} // namespace config
} // namespace network
} // namespace libbitcoin

#endif
