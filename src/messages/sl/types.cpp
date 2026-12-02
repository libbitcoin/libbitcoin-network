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
#include <bitcoin/network/messages/sl/types.hpp>

#include <algorithm>
#include <iterator>
#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

std::string read_text(const capnp::struct_reader& source,
    size_t pointer) NOEXCEPT
{
    return std::string{ source.get_text(pointer) };
}

data_chunk read_data(const capnp::struct_reader& source,
    size_t pointer) NOEXCEPT
{
    const auto data = source.get_data(pointer);
    return { data.begin(), data.end() };
}

void write_text(capnp::struct_builder& sink, size_t pointer,
    const std::string& value) NOEXCEPT
{
    if (!value.empty())
        sink.set_text(pointer, value);
}

void write_data(capnp::struct_builder& sink, size_t pointer,
    const data_chunk& value) NOEXCEPT
{
    if (!value.empty())
        sink.set_data(pointer, value);
}

bool read_hash(hash_digest& out, const capnp::struct_reader& source,
    size_t pointer) NOEXCEPT
{
    const auto data = source.get_data(pointer);
    if (data.size() != hash_size)
        return false;

    std::copy(data.begin(), data.end(), out.begin());
    return true;
}

bool read_hashes(hashes& out, const capnp::struct_reader& source,
    size_t pointer) NOEXCEPT
{
    const auto data = source.get_data(pointer);
    if (!is_zero(data.size() % hash_size))
        return false;

    out.resize(data.size() / hash_size);
    auto from = data.begin();
    for (auto& hash: out)
    {
        const auto to = std::next(from, hash_size);
        std::copy(from, to, hash.begin());
        from = to;
    }

    return true;
}

void write_hash(capnp::struct_builder& sink, size_t pointer,
    const hash_digest& value) NOEXCEPT
{
    sink.set_data(pointer, value);
}

void write_hashes(capnp::struct_builder& sink, size_t pointer,
    const hashes& value) NOEXCEPT
{
    if (value.empty())
        return;

    data_chunk data{};
    data.reserve(value.size() * hash_size);
    for (const auto& hash: value)
        data.insert(data.end(), hash.begin(), hash.end());

    sink.set_data(pointer, data);
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
