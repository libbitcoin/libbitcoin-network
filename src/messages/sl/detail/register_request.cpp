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
#include <bitcoin/network/messages/sl/detail/register_request.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

// static
typename register_request::cptr register_request::deserialize(
    const capnp::struct_reader& source) NOEXCEPT
{
    register_request out{};
    out.user_identity = read_text(source, 0);
    out.user_agent = read_text(source, 1);
    out.nominal_hash_rate = source.get<uint64_t>(0);

    return to_shared(std::move(out));
}

void register_request::serialize(capnp::struct_builder& sink) const NOEXCEPT
{
    sink.set<uint64_t>(0, nominal_hash_rate);
    write_text(sink, 0, user_identity);
    write_text(sink, 1, user_agent);
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
