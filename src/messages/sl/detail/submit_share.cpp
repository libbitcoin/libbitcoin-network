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
#include <bitcoin/network/messages/sl/detail/submit_share.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

// static
typename submit_share::cptr submit_share::deserialize(
    const capnp::struct_reader& source) NOEXCEPT
{
    submit_share out{};
    out.share_id = source.get<uint8_t>(0);
    out.job_id = source.get<uint32_t>(1);
    out.nonce = source.get<uint32_t>(2);
    out.ntime = source.get<uint32_t>(3);
    out.version = source.get<uint32_t>(4);
    out.miner_extranonce = read_data(source, 0);
    out.miner_graffiti = read_data(source, 1);
    out.miner_vout_count = source.get<uint16_t>(1);
    out.miner_vouts = read_data(source, 2);
    out.coinbase_weight_need = source.get<uint32_t>(5);
    out.target_id = source.get<uint8_t>(1);

    return to_shared(std::move(out));
}

void submit_share::serialize(capnp::struct_builder& sink) const NOEXCEPT
{
    sink.set<uint8_t>(0, share_id);
    sink.set<uint32_t>(1, job_id);
    sink.set<uint32_t>(2, nonce);
    sink.set<uint32_t>(3, ntime);
    sink.set<uint32_t>(4, version);
    sink.set<uint16_t>(1, miner_vout_count);
    sink.set<uint32_t>(5, coinbase_weight_need);
    sink.set<uint8_t>(1, target_id);
    write_data(sink, 0, miner_extranonce);
    write_data(sink, 1, miner_graffiti);
    write_data(sink, 2, miner_vouts);
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
