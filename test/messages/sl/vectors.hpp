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
// at 43aa386d (BSD-2-Clause OR CC0-1.0), unprefixed. The target identifier
// (set_target and submit_share_targeted) is not yet in the spec.

namespace vectors {

const auto register_request = bc::system::base16_chunk(
    "0000000009000000000000000100010000000000000000000000000001000200"
    "0088526a740000000500000032000000050000006a0000006178653031000000"
    "42697461786520556c74726100000000");

const auto register_response = bc::system::base16_chunk(
    "000000000b000000000000000100010001000000000000000000000001000400"
    "00000000f9beb4d90d0000003a0000000d000000320000000d00000022000000"
    "0000000000000000706f6f6c3031000072656164790000000102030400000000");

const auto mining_job = bc::system::base16_chunk(
    "0000000024000000000000000100010002000000000000000000000008000600"
    "65000000e0ffff1f02000000ffffffff00000000010004000000002000f15365"
    "978a051740d10c00a04f9b1500000000a04f9b1500000000401f000020000000"
    "150000003a000000000000000000000000000000000000000d0000007a010000"
    "21000000020200003d000000020100000320a107534cff000000000000000000"
    "266a24aa21a9ed00000000000000000000000000000000000000000000000000"
    "0000000000000000aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
    "aaaaaaaaaaaaaaaabbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
    "bbbbbbbbbbbbbbbbab948491071265ad552351d0ad625745668da54b01720100"
    "0000000000000000");

const auto submit_share_server = bc::system::base16_chunk(
    "000000000a000000000000000100010003000000000000000000000003000300"
    "5300000065000000785634120af1536500200020e80100000900000042000000"
    "000000000000000000000000000000000102030400000201");

const auto submit_share_miner = bc::system::base16_chunk(
    "0000000010000000000000000100010003000000000000000000000003000300"
    "5400010065000000795634120af1536500200020840200000900000042000000"
    "090000002a000000090000001201000001020304000002016178653031000000"
    "a04f9b15000000001976a9141111111111111111111111111111111111111111"
    "88ac000000000000");

const auto share_response = bc::system::base16_chunk(
    "0000000005000000000000000100010004000000000000000000000001000100"
    "54000000650000000000000000000000");

const auto submit_share_targeted = bc::system::base16_chunk(
    "000000000a000000000000000100010003000000000000000000000003000300"
    "5307000065000000785634120af1536500200020e80100000900000042000000"
    "000000000000000000000000000000000102030400000201");

const auto set_target = bc::system::base16_chunk(
    "0000000009000000000000000100010005000000000000000000000001000100"
    "0700000000000000010000000201000000000000000000000000000000000000"
    "00000000000000000000000000000100");

} // namespace vectors

#endif
