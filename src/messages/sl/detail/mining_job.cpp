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
#include <bitcoin/network/messages/sl/detail/mining_job.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

// static
typename mining_job::cptr mining_job::deserialize(
    const capnp::struct_reader& source) NOEXCEPT
{
    mining_job out{};
    out.job_id = source.get<uint32_t>(0);
    out.version_rolling_mask = source.get<uint32_t>(1);
    out.coinbase_version = source.get<uint32_t>(2);
    out.coinbase_sequence = source.get<uint32_t>(3);
    out.coinbase_lock_time = source.get<uint32_t>(4);
    out.script_sig_head = read_data(source, 0);
    out.template_graffiti = read_data(source, 1);
    out.script_sig_tail = read_data(source, 2);
    out.template_vout_count = source.get<uint16_t>(10);
    out.template_vouts = read_data(source, 3);
    out.version = source.get<uint32_t>(6);
    out.ntime = source.get<uint32_t>(7);
    out.nbits = source.get<uint32_t>(8);
    out.height = source.get<uint32_t>(9);
    out.total_sats = source.get<uint64_t>(5);
    out.unallocated_sats = source.get<uint64_t>(6);
    out.tx_count = source.get<uint16_t>(11);
    out.coinbase_weight_budget = source.get<uint32_t>(14);
    out.graffiti_budget = source.get<uint8_t>(60);
    out.script_sig_len = source.get<uint8_t>(61);

    if (!read_hashes(out.merkle_path, source, 4) ||
        !read_hash(out.prev_hash, source, 5))
        return {};

    return to_shared(std::move(out));
}

void mining_job::serialize(capnp::struct_builder& sink) const NOEXCEPT
{
    sink.set<uint32_t>(0, job_id);
    sink.set<uint32_t>(1, version_rolling_mask);
    sink.set<uint32_t>(2, coinbase_version);
    sink.set<uint32_t>(3, coinbase_sequence);
    sink.set<uint32_t>(4, coinbase_lock_time);
    sink.set<uint16_t>(10, template_vout_count);
    sink.set<uint32_t>(6, version);
    sink.set<uint32_t>(7, ntime);
    sink.set<uint32_t>(8, nbits);
    sink.set<uint32_t>(9, height);
    sink.set<uint64_t>(5, total_sats);
    sink.set<uint64_t>(6, unallocated_sats);
    sink.set<uint16_t>(11, tx_count);
    sink.set<uint32_t>(14, coinbase_weight_budget);
    sink.set<uint8_t>(60, graffiti_budget);
    sink.set<uint8_t>(61, script_sig_len);
    write_data(sink, 0, script_sig_head);
    write_data(sink, 1, template_graffiti);
    write_data(sink, 2, script_sig_tail);
    write_data(sink, 3, template_vouts);
    write_hashes(sink, 4, merkle_path);
    write_hash(sink, 5, prev_hash);
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
