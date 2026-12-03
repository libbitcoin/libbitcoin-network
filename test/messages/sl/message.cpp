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
#include "../../test.hpp"
#include "vectors.hpp"

BC_AUTO_TEST_SUITE(sl_message_tests)

using namespace bc::system;
using namespace network::messages::sl;

constexpr size_t maximum = 1024 * 1024;

// Read a message.
static frame read_frame(const data_chunk& data)
{
    frame value{};
    value.maximum = maximum;
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    reader.put({ data.data(), data.size() }, ec);
    return value;
}

// Write a message.
template <typename Message>
static data_chunk write_frame(const Message& message)
{
    frame value{};
    value.message = network::rpc::any_t{ to_shared(message) };
    value.index = registry::index_of<Message>();
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    return ec ? data_chunk{} : *value.data;
}

// register_request

BC_AUTO_TEST_CASE(sl_message__register_request__read__expected)
{
    const auto value = read_frame(vectors::register_request);
    const auto message = value.payload.get<const register_request>();
    BC_REQUIRE(!value.fault);
    BC_REQUIRE_EQUAL(value.identifier, identifiers::register_request);
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->user_identity, "axe01");
    BC_REQUIRE_EQUAL(message->user_agent, "Bitaxe Ultra");
    BC_REQUIRE_EQUAL(message->nominal_hash_rate, 500000000000u);
}

BC_AUTO_TEST_CASE(sl_message__register_request__write__expected)
{
    register_request message{};
    message.user_identity = "axe01";
    message.user_agent = "Bitaxe Ultra";
    message.nominal_hash_rate = 500000000000u;
    BC_REQUIRE_EQUAL(write_frame(message), vectors::register_request);
}

// register_response

BC_AUTO_TEST_CASE(sl_message__register_response__read__expected)
{
    const auto value = read_frame(vectors::register_response);
    const auto message = value.payload.get<const register_response>();
    BC_REQUIRE(message);
    BC_REQUIRE(message->status == register_status::accepted);
    BC_REQUIRE_EQUAL(message->server_identity, "pool01");
    BC_REQUIRE_EQUAL(message->server_agent, "ready");
    BC_REQUIRE_EQUAL(message->network_magic, 0xd9b4bef9u);
    BC_REQUIRE_EQUAL(message->session_extranonce, base16_chunk("01020304"));
    BC_REQUIRE(message->reject_reason.empty());
}

BC_AUTO_TEST_CASE(sl_message__register_response__write__expected)
{
    register_response message{};
    message.status = register_status::accepted;
    message.server_identity = "pool01";
    message.server_agent = "ready";
    message.network_magic = 0xd9b4bef9u;
    message.session_extranonce = base16_chunk("01020304");
    BC_REQUIRE_EQUAL(write_frame(message), vectors::register_response);
}

// mining_job

BC_AUTO_TEST_CASE(sl_message__mining_job__read__expected)
{
    const auto value = read_frame(vectors::mining_job);
    const auto message = value.payload.get<const mining_job>();
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->job_id, 101u);
    BC_REQUIRE_EQUAL(message->version_rolling_mask, 0x1fffffe0u);
    BC_REQUIRE_EQUAL(message->coinbase_version, 2u);
    BC_REQUIRE_EQUAL(message->coinbase_sequence, 0xffffffffu);
    BC_REQUIRE_EQUAL(message->coinbase_lock_time, 0u);
    BC_REQUIRE_EQUAL(message->script_sig_head, base16_chunk("0320a107534cff"));
    BC_REQUIRE(message->template_graffiti.empty());
    BC_REQUIRE(message->script_sig_tail.empty());
    BC_REQUIRE_EQUAL(message->template_vout_count, 1u);
    BC_REQUIRE_EQUAL(message->template_vouts, base16_chunk("0000000000000000266a24aa21a9ed0000000000000000000000000000000000000000000000000000000000000000"));
    BC_REQUIRE_EQUAL(message->merkle_path.size(), 2u);
    BC_REQUIRE_EQUAL(message->merkle_path.front(), base16_array("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
    BC_REQUIRE_EQUAL(message->merkle_path.back(), base16_array("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"));
    BC_REQUIRE_EQUAL(message->version, 0x20000000u);
    BC_REQUIRE_EQUAL(message->prev_hash, base16_array("ab948491071265ad552351d0ad625745668da54b017201000000000000000000"));
    BC_REQUIRE_EQUAL(message->ntime, 1700000000u);
    BC_REQUIRE_EQUAL(message->nbits, 0x17058a97u);
    BC_REQUIRE_EQUAL(message->height, 840000u);
    BC_REQUIRE_EQUAL(message->total_sats, 362500000u);
    BC_REQUIRE_EQUAL(message->unallocated_sats, 362500000u);
    BC_REQUIRE_EQUAL(message->tx_count, 4u);
    BC_REQUIRE_EQUAL(message->coinbase_weight_budget, 8000u);
    BC_REQUIRE_EQUAL(message->graffiti_budget, 32u);
    BC_REQUIRE_EQUAL(message->script_sig_len, 0u);
}

BC_AUTO_TEST_CASE(sl_message__mining_job__write__expected)
{
    mining_job message{};
    message.job_id = 101u;
    message.version_rolling_mask = 0x1fffffe0u;
    message.coinbase_version = 2u;
    message.coinbase_sequence = 0xffffffffu;
    message.coinbase_lock_time = 0u;
    message.script_sig_head = base16_chunk("0320a107534cff");
    message.template_vout_count = 1u;
    message.template_vouts = base16_chunk("0000000000000000266a24aa21a9ed0000000000000000000000000000000000000000000000000000000000000000");
    message.merkle_path = { base16_array("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), base16_array("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb") };
    message.version = 0x20000000u;
    message.prev_hash = base16_array("ab948491071265ad552351d0ad625745668da54b017201000000000000000000");
    message.ntime = 1700000000u;
    message.nbits = 0x17058a97u;
    message.height = 840000u;
    message.total_sats = 362500000u;
    message.unallocated_sats = 362500000u;
    message.tx_count = 4u;
    message.coinbase_weight_budget = 8000u;
    message.graffiti_budget = 32u;
    message.script_sig_len = 0u;
    BC_REQUIRE_EQUAL(write_frame(message), vectors::mining_job);
}

// submit_share

BC_AUTO_TEST_CASE(sl_message__submit_share__server_managed_read__expected)
{
    const auto value = read_frame(vectors::submit_share_server);
    const auto message = value.payload.get<const submit_share>();
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->share_id, 83u);
    BC_REQUIRE_EQUAL(message->job_id, 101u);
    BC_REQUIRE_EQUAL(message->nonce, 0x12345678u);
    BC_REQUIRE_EQUAL(message->ntime, 1700000010u);
    BC_REQUIRE_EQUAL(message->version, 0x20002000u);
    BC_REQUIRE_EQUAL(message->miner_extranonce, base16_chunk("0102030400000201"));
    BC_REQUIRE(message->miner_graffiti.empty());
    BC_REQUIRE_EQUAL(message->miner_vout_count, 0u);
    BC_REQUIRE(message->miner_vouts.empty());
    BC_REQUIRE_EQUAL(message->coinbase_weight_need, 488u);
    BC_REQUIRE_EQUAL(message->target_id, 0u);
}

BC_AUTO_TEST_CASE(sl_message__submit_share__targeted_read__expected)
{
    const auto value = read_frame(vectors::submit_share_targeted);
    const auto message = value.payload.get<const submit_share>();
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->share_id, 83u);
    BC_REQUIRE_EQUAL(message->target_id, 7u);
    BC_REQUIRE_EQUAL(message->job_id, 101u);
    BC_REQUIRE_EQUAL(message->coinbase_weight_need, 488u);
}

BC_AUTO_TEST_CASE(sl_message__submit_share__targeted_write__expected)
{
    submit_share message{};
    message.share_id = 83u;
    message.target_id = 7u;
    message.job_id = 101u;
    message.nonce = 0x12345678u;
    message.ntime = 1700000010u;
    message.version = 0x20002000u;
    message.miner_extranonce = base16_chunk("0102030400000201");
    message.coinbase_weight_need = 488u;
    BC_REQUIRE_EQUAL(write_frame(message), vectors::submit_share_targeted);
}

BC_AUTO_TEST_CASE(sl_message__submit_share__server_managed_write__expected)
{
    submit_share message{};
    message.share_id = 83u;
    message.job_id = 101u;
    message.nonce = 0x12345678u;
    message.ntime = 1700000010u;
    message.version = 0x20002000u;
    message.miner_extranonce = base16_chunk("0102030400000201");
    message.coinbase_weight_need = 488u;
    BC_REQUIRE_EQUAL(write_frame(message), vectors::submit_share_server);
}

BC_AUTO_TEST_CASE(sl_message__submit_share__miner_managed_read__expected)
{
    const auto value = read_frame(vectors::submit_share_miner);
    const auto message = value.payload.get<const submit_share>();
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->share_id, 84u);
    BC_REQUIRE_EQUAL(message->nonce, 0x12345679u);
    BC_REQUIRE_EQUAL(message->miner_extranonce, base16_chunk("0102030400000201"));
    BC_REQUIRE_EQUAL(message->miner_graffiti, base16_chunk("6178653031"));
    BC_REQUIRE_EQUAL(message->miner_vout_count, 1u);
    BC_REQUIRE_EQUAL(message->miner_vouts, base16_chunk("a04f9b15000000001976a914111111111111111111111111111111111111111188ac"));
    BC_REQUIRE_EQUAL(message->coinbase_weight_need, 644u);
}

BC_AUTO_TEST_CASE(sl_message__submit_share__miner_managed_write__expected)
{
    submit_share message{};
    message.share_id = 84u;
    message.job_id = 101u;
    message.nonce = 0x12345679u;
    message.ntime = 1700000010u;
    message.version = 0x20002000u;
    message.miner_extranonce = base16_chunk("0102030400000201");
    message.miner_graffiti = base16_chunk("6178653031");
    message.miner_vout_count = 1u;
    message.miner_vouts = base16_chunk("a04f9b15000000001976a914111111111111111111111111111111111111111188ac");
    message.coinbase_weight_need = 644u;
    BC_REQUIRE_EQUAL(write_frame(message), vectors::submit_share_miner);
}

// share_response

BC_AUTO_TEST_CASE(sl_message__share_response__read__expected)
{
    const auto value = read_frame(vectors::share_response);
    const auto message = value.payload.get<const share_response>();
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->share_id, 84u);
    BC_REQUIRE_EQUAL(message->job_id, 101u);
    BC_REQUIRE(message->status == share_status::accepted);
    BC_REQUIRE(!message->block_found);
    BC_REQUIRE(message->reason.empty());
}

BC_AUTO_TEST_CASE(sl_message__share_response__write__expected)
{
    share_response message{};
    message.share_id = 84u;
    message.job_id = 101u;
    message.status = share_status::accepted;
    BC_REQUIRE_EQUAL(write_frame(message), vectors::share_response);
}

BC_AUTO_TEST_CASE(sl_message__share_response__block_found_reason__round_trip)
{
    share_response message{};
    message.share_id = 1u;
    message.job_id = 2u;
    message.status = share_status::rejected;
    message.block_found = true;
    message.reason = "low difficulty";
    const auto value = read_frame(write_frame(message));
    const auto out = value.payload.get<const share_response>();
    BC_REQUIRE(out);
    BC_REQUIRE(out->status == share_status::rejected);
    BC_REQUIRE(out->block_found);
    BC_REQUIRE_EQUAL(out->reason, "low difficulty");
}

// set_target

BC_AUTO_TEST_CASE(sl_message__set_target__read__expected)
{
    const auto value = read_frame(vectors::set_target);
    const auto message = value.payload.get<const set_target>();
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->target, base16_array("0000000000000000000000000000000000000000000000000000000000000100"));
    BC_REQUIRE_EQUAL(message->target_id, 7u);
}

BC_AUTO_TEST_CASE(sl_message__set_target__write__expected)
{
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    message.target_id = 7u;
    BC_REQUIRE_EQUAL(write_frame(message), vectors::set_target);
}

BC_AUTO_TEST_SUITE_END()
