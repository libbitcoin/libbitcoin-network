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
#ifndef LIBBITCOIN_NETWORK_MESSAGES_SL_ENUMS_IDENTIFIERS_HPP
#define LIBBITCOIN_NETWORK_MESSAGES_SL_ENUMS_IDENTIFIERS_HPP

#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {
namespace identifiers {

/// StratumMessage union discriminants.
enum identifier_t : uint16_t
{
    register_request = 0,
    register_response = 1,
    mining_job = 2,
    submit_share = 3,
    share_response = 4,
    set_target = 5
};

} // namespace identifiers
} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin

#endif
