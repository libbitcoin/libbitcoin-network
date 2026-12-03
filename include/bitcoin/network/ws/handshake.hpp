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
#ifndef LIBBITCOIN_NETWORK_WS_HANDSHAKE_HPP
#define LIBBITCOIN_NETWORK_WS_HANDSHAKE_HPP

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/http/bodies.hpp>
#include <bitcoin/network/messages/http/header.hpp>
#include <bitcoin/network/messages/http/message.hpp>

namespace libbitcoin {
namespace network {
namespace ws {

/// A handshake response.
using response = http::message<false, http::string_body>;

/// Validate websocket upgrade request (rfc6455, version 13)
/// and set response: switching protocols on success, otherwise
/// error status (with reason as body, or supported version).
/// The protocol, if not empty, is selected if offered by the request.
BCT_API code accept(response& out, const http::request_header& request,
    const std::string_view& protocol={}) NOEXCEPT;

} // namespace ws
} // namespace network
} // namespace libbitcoin

#endif
