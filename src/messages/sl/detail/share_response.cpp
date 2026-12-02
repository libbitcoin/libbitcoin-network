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
#include <bitcoin/network/messages/sl/detail/share_response.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

// static
typename share_response::cptr share_response::deserialize(
    const capnp::struct_reader& source) NOEXCEPT
{
    share_response out{};
    out.share_id = source.get<uint8_t>(0);
    out.job_id = source.get<uint32_t>(1);
    out.status = static_cast<share_status>(source.get<uint16_t>(1));
    out.block_found = source.get_bool(8);
    out.reason = read_text(source, 0);

    return to_shared(std::move(out));
}

void share_response::serialize(capnp::struct_builder& sink) const NOEXCEPT
{
    sink.set<uint8_t>(0, share_id);
    sink.set<uint32_t>(1, job_id);
    sink.set<uint16_t>(1, to_value(status));
    sink.set_bool(8, block_found);
    write_text(sink, 0, reason);
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
