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
#ifndef LIBBITCOIN_NETWORK_MESSAGES_SL_SHARE_RESPONSE_HPP
#define LIBBITCOIN_NETWORK_MESSAGES_SL_SHARE_RESPONSE_HPP

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/enums/identifiers.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

/// ShareResponse (server to client).
struct BCT_API share_response
{
    typedef std::shared_ptr<const share_response> cptr;

    static constexpr uint16_t identifier{ identifiers::share_response };
    static constexpr size_t data{ 1 };
    static constexpr size_t pointers{ 1 };

    static cptr deserialize(
        const system::capnp::struct_reader& source) NOEXCEPT;
    void serialize(system::capnp::struct_builder& sink) const NOEXCEPT;

    uint8_t share_id;
    uint32_t job_id;
    share_status status;
    bool block_found;
    std::string reason;
};

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
