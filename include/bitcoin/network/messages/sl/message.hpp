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

/// Serialize message object to its capnp stream (unprefixed).
/// Returns nullptr if serialization fails for any reason (unexpected).
template <typename Message>
inline system::chunk_ptr serialize(const Message& message) NOEXCEPT
{
    using namespace system;
    capnp::builder builder{};
    auto envelope = builder.root(envelope_data, envelope_pointers);
    envelope.set<uint16_t>(discriminant, Message::identifier);
    auto body = envelope.init_struct(member, Message::data, Message::pointers);
    message.serialize(body);
    return builder ? move_shared(builder.stream()) : chunk_ptr{};
}

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
