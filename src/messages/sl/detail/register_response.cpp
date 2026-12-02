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
#include <bitcoin/network/messages/sl/detail/register_response.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/types.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

// static
typename register_response::cptr register_response::deserialize(
    const capnp::struct_reader& source) NOEXCEPT
{
    register_response out{};
    out.status = static_cast<register_status>(source.get<uint16_t>(0));
    out.server_identity = read_text(source, 0);
    out.server_agent = read_text(source, 1);
    out.network_magic = source.get<uint32_t>(1);
    out.session_extranonce = read_data(source, 2);
    out.reject_reason = read_text(source, 3);

    return to_shared(std::move(out));
}

void register_response::serialize(capnp::struct_builder& sink) const NOEXCEPT
{
    sink.set<uint16_t>(0, to_value(status));
    sink.set<uint32_t>(1, network_magic);
    write_text(sink, 0, server_identity);
    write_text(sink, 1, server_agent);
    write_data(sink, 2, session_extranonce);
    write_text(sink, 3, reject_reason);
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
