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
#ifndef LIBBITCOIN_NETWORK_MESSAGES_SL_MESSAGE_HPP
#define LIBBITCOIN_NETWORK_MESSAGES_SL_MESSAGE_HPP

#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

/// StratumMessage, the union discriminant and the pointer to its member.
constexpr size_t envelope_data = 1;
constexpr size_t envelope_pointers = 1;
constexpr size_t discriminant = 0;
constexpr size_t member = 0;

/// Bytes of the capnp stream length prefix (tcp).
constexpr size_t prefix = sizeof(uint32_t);

/// Build message object into its capnp stream.
template <typename Message>
inline void build(system::capnp::builder& builder,
    const Message& message) NOEXCEPT
{
    auto envelope = builder.root(envelope_data, envelope_pointers);
    envelope.set<uint16_t>(discriminant, Message::identifier);
    auto body = envelope.init_struct(member, Message::data, Message::pointers);
    message.serialize(body);
}

/// Bytes of the capnp stream (unprefixed) of the message.
/// Returns zero if serialization fails for any reason (unexpected).
template <typename Message>
inline size_t size(const Message& message) NOEXCEPT
{
    auto builder = system::capnp::builder::sizer();
    build(builder, message);
    return builder ? builder.size() : zero;
}

/// Serialize message object to its capnp stream, into data sized to the
/// stream, or to its prefix and stream if prefixed.
/// Returns false if serialization fails for any reason (unexpected).
template <typename Message>
inline bool serialize(const Message& message, const system::data_slab& data,
    bool prefixed) NOEXCEPT
{
    using namespace system;
    const auto head = prefixed ? prefix : zero;
    if (data.size() < head)
        return false;

    const data_slab stream(std::next(data.begin(), head), data.end());
    capnp::builder builder{ stream };
    build(builder, message);
    if (!builder || builder.size() != stream.size())
        return false;

    if (prefixed)
        unsafe_to_big_endian(data.data(),
            possible_narrow_cast<uint32_t>(stream.size()));

    return true;
}

/// Serialize message object to its capnp stream, prefixed if prefixed.
/// Returns nullptr if serialization fails for any reason (unexpected).
template <typename Message>
inline system::chunk_ptr serialize(const Message& message,
    bool prefixed=false) NOEXCEPT
{
    using namespace system;
    const auto size = sl::size(message);
    if (is_zero(size))
        return {};

    const auto head = prefixed ? prefix : zero;
    const auto data = emplace_shared<data_chunk>(ceilinged_add(head, size));
    return serialize(message, data_slab{ *data }, prefixed) ? data :
        chunk_ptr{};
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
