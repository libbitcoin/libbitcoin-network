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
#ifndef LIBBITCOIN_NETWORK_INTERFACES_SL_DISPATCH_HPP
#define LIBBITCOIN_NETWORK_INTERFACES_SL_DISPATCH_HPP

#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/messages.hpp>

namespace libbitcoin {
namespace network {
namespace rpc {

struct sl_dispatch
{
    /// Unsubscriber requires bool handlers, injects `code` parameter.
    template <typename... Args>
    using subscriber = network::unsubscriber<Args...>;

    /// dispatcher.subscribe(std::forward<signature>(handler));
    template <class Message>
    using signature = std::function<bool(const code&,
        const typename Message::cptr&)>;

    /// Messages exchanged after registration.
    static constexpr std::tuple messages
    {
        method<"mining_job", messages::sl::mining_job::cptr>{},
        method<"submit_share", messages::sl::submit_share::cptr>{},
        method<"share_response", messages::sl::share_response::cptr>{},
        method<"set_target", messages::sl::set_target::cptr>{}
    };

    /// Registration methods (exchanged before registration completes).
    static constexpr std::tuple handshake
    {
        method<"register_request", messages::sl::register_request::cptr>{},
        method<"register_response", messages::sl::register_response::cptr>{}
    };

    /// The channel dispatches on the union (the wire carries both).
    static constexpr auto methods = std::tuple_cat(handshake, messages);
};

} // namespace rpc
} // namespace network
} // namespace libbitcoin

#endif
