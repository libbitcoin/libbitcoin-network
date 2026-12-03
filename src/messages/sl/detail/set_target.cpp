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
#include <bitcoin/network/messages/sl/detail/set_target.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

// static
typename set_target::cptr set_target::deserialize(
    const capnp::struct_reader& source) NOEXCEPT
{
    set_target out{};

    if (!read_hash(out.target, source, 0))
        return {};

    out.target_id = source.get<uint8_t>(0);
    return to_shared(std::move(out));
}

void set_target::serialize(capnp::struct_builder& sink) const NOEXCEPT
{
    write_hash(sink, 0, target);
    sink.set<uint8_t>(0, target_id);
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
