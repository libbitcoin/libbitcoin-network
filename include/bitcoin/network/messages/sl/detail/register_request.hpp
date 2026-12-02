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
#ifndef LIBBITCOIN_NETWORK_MESSAGES_SL_REGISTER_REQUEST_HPP
#define LIBBITCOIN_NETWORK_MESSAGES_SL_REGISTER_REQUEST_HPP

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/enums/identifiers.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

/// RegisterRequest (client to server).
struct BCT_API register_request
{
    typedef std::shared_ptr<const register_request> cptr;

    static constexpr uint16_t identifier{ identifiers::register_request };
    static constexpr size_t data{ 1 };
    static constexpr size_t pointers{ 2 };

    static cptr deserialize(
        const system::capnp::struct_reader& source) NOEXCEPT;
    void serialize(system::capnp::struct_builder& sink) const NOEXCEPT;

    std::string user_identity;
    std::string user_agent;
    uint64_t nominal_hash_rate;
};

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
