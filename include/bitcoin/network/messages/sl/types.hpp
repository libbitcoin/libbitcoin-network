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
#ifndef LIBBITCOIN_NETWORK_MESSAGES_SL_TYPES_HPP
#define LIBBITCOIN_NETWORK_MESSAGES_SL_TYPES_HPP

#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

/// RegisterResponse status.
enum class register_status : uint16_t
{
    accepted = 0,
    unauthorized = 1,
    rejected = 2
};

/// ShareResponse status.
enum class share_status : uint16_t
{
    accepted = 0,
    stale = 1,
    rejected = 2
};

/// Pointer fields, null when empty.
BCT_API std::string read_text(const system::capnp::struct_reader& source,
    size_t pointer) NOEXCEPT;
BCT_API system::data_chunk read_data(
    const system::capnp::struct_reader& source, size_t pointer) NOEXCEPT;
BCT_API void write_text(system::capnp::struct_builder& sink, size_t pointer,
    const std::string& value) NOEXCEPT;
BCT_API void write_data(system::capnp::struct_builder& sink, size_t pointer,
    const system::data_chunk& value) NOEXCEPT;

/// Hash data fields, false if not one hash (or a whole number of hashes).
BCT_API bool read_hash(system::hash_digest& out,
    const system::capnp::struct_reader& source, size_t pointer) NOEXCEPT;
BCT_API bool read_hashes(system::hashes& out,
    const system::capnp::struct_reader& source, size_t pointer) NOEXCEPT;
BCT_API void write_hash(system::capnp::struct_builder& sink, size_t pointer,
    const system::hash_digest& value) NOEXCEPT;
BCT_API void write_hashes(system::capnp::struct_builder& sink, size_t pointer,
    const system::hashes& value) NOEXCEPT;

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
