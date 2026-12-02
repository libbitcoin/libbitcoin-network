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
#ifndef LIBBITCOIN_NETWORK_TEST_MESSAGES_SL_VECTORS_HPP
#define LIBBITCOIN_NETWORK_TEST_MESSAGES_SL_VECTORS_HPP

#include "../../test.hpp"

// github.com/mutatrum/stratum-local spec/bip-stratum-local/test-vectors.md
// at 43aa386d (BSD-2-Clause OR CC0-1.0), framed (length prefixed).

namespace vectors {

const auto register_request = bc::system::base16_chunk(
    "0000005000000000090000000000000001000100000000000000000000000000"
    "010002000088526a740000000500000032000000050000006a00000061786530"
    "3100000042697461786520556c74726100000000");

const auto register_response = bc::system::base16_chunk(
    "00000060000000000b0000000000000001000100010000000000000000000000"
    "0100040000000000f9beb4d90d0000003a0000000d000000320000000d000000"
    "220000000000000000000000706f6f6c30310000726561647900000001020304"
    "00000000");

const auto mining_job = bc::system::base16_chunk(
    "0000012800000000240000000000000001000100020000000000000000000000"
    "0800060065000000e0ffff1f02000000ffffffff000000000100040000000020"
    "00f15365978a051740d10c00a04f9b1500000000a04f9b1500000000401f0000"
    "20000000150000003a000000000000000000000000000000000000000d000000"
    "7a01000021000000020200003d000000020100000320a107534cff0000000000"
    "00000000266a24aa21a9ed000000000000000000000000000000000000000000"
    "000000000000000000000000aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
    "aaaaaaaaaaaaaaaaaaaaaaaabbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
    "bbbbbbbbbbbbbbbbbbbbbbbbab948491071265ad552351d0ad625745668da54b"
    "017201000000000000000000");

const auto submit_share_server = bc::system::base16_chunk(
    "00000058000000000a0000000000000001000100030000000000000000000000"
    "030003005300000065000000785634120af1536500200020e801000009000000"
    "42000000000000000000000000000000000000000102030400000201");

const auto submit_share_miner = bc::system::base16_chunk(
    "0000008800000000100000000000000001000100030000000000000000000000"
    "030003005400010065000000795634120af15365002000208402000009000000"
    "42000000090000002a0000000900000012010000010203040000020161786530"
    "31000000a04f9b15000000001976a91411111111111111111111111111111111"
    "1111111188ac000000000000");

const auto share_response = bc::system::base16_chunk(
    "0000003000000000050000000000000001000100040000000000000000000000"
    "0100010054000000650000000000000000000000");

const auto set_target = bc::system::base16_chunk(
    "0000004800000000080000000000000001000100050000000000000000000000"
    "0000010001000000020100000000000000000000000000000000000000000000"
    "000000000000000000000100");

} // namespace vectors

#endif
