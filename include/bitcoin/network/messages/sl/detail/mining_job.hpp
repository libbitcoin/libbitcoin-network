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
#ifndef LIBBITCOIN_NETWORK_MESSAGES_SL_MINING_JOB_HPP
#define LIBBITCOIN_NETWORK_MESSAGES_SL_MINING_JOB_HPP

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/enums/identifiers.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

/// MiningJob (server to client).
struct BCT_API mining_job
{
    typedef std::shared_ptr<const mining_job> cptr;

    static constexpr uint16_t identifier{ identifiers::mining_job };
    static constexpr size_t data{ 8 };
    static constexpr size_t pointers{ 6 };

    static cptr deserialize(
        const system::capnp::struct_reader& source) NOEXCEPT;
    void serialize(system::capnp::struct_builder& sink) const NOEXCEPT;

    uint32_t job_id;
    uint32_t version_rolling_mask;
    uint32_t coinbase_version;
    uint32_t coinbase_sequence;
    uint32_t coinbase_lock_time;
    system::data_chunk script_sig_head;
    system::data_chunk template_graffiti;
    system::data_chunk script_sig_tail;
    uint16_t template_vout_count;
    system::data_chunk template_vouts;
    system::hashes merkle_path;
    uint32_t version;
    system::hash_digest prev_hash;
    uint32_t ntime;
    uint32_t nbits;
    uint32_t height;
    uint64_t total_sats;
    uint64_t unallocated_sats;
    uint16_t tx_count;
    uint32_t coinbase_weight_budget;
    uint8_t graffiti_budget;
    uint8_t script_sig_len;
};

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
