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
#ifndef LIBBITCOIN_NETWORK_MESSAGES_SL_SUBMIT_SHARE_HPP
#define LIBBITCOIN_NETWORK_MESSAGES_SL_SUBMIT_SHARE_HPP

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/enums/identifiers.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

/// SubmitShare (client to server).
struct BCT_API submit_share
{
    typedef std::shared_ptr<const submit_share> cptr;

    static constexpr uint16_t identifier{ identifiers::submit_share };
    static constexpr size_t data{ 3 };
    static constexpr size_t pointers{ 3 };

    static cptr deserialize(
        const system::capnp::struct_reader& source) NOEXCEPT;
    void serialize(system::capnp::struct_builder& sink) const NOEXCEPT;

    uint8_t share_id;
    uint32_t job_id;
    uint32_t nonce;
    uint32_t ntime;
    uint32_t version;
    system::data_chunk miner_extranonce;
    system::data_chunk miner_graffiti;
    uint16_t miner_vout_count;
    system::data_chunk miner_vouts;
    uint32_t coinbase_weight_need;
    uint8_t target_id;
};

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
