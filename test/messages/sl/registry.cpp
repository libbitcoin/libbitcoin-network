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

BC_AUTO_TEST_SUITE(sl_registry_tests)

using namespace bc::system;
using namespace network::messages::sl;

static set_target targeted()
{
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    return message;
}

static_assert(registry::size == 6_size);
static_assert(registry::unknown == registry::size);
static_assert(registry::handshakes == 2_size);
static_assert(registry::index_of<register_request>() == 0_size);
static_assert(registry::index_of<register_response>() == 1_size);
static_assert(registry::index_of<body>() == registry::unknown);
static_assert(registry::index(uint16_t{ identifiers::register_request }) == registry::index_of<register_request>());
static_assert(registry::index(uint16_t{ identifiers::register_response }) == registry::index_of<register_response>());
static_assert(registry::index(uint16_t{ identifiers::mining_job }) == registry::index_of<mining_job>());
static_assert(registry::index(uint16_t{ identifiers::submit_share }) == registry::index_of<submit_share>());
static_assert(registry::index(uint16_t{ identifiers::share_response }) == registry::index_of<share_response>());
static_assert(registry::index(uint16_t{ identifiers::set_target }) == registry::index_of<set_target>());
static_assert(registry::index(uint16_t{ 6 }) == registry::unknown);
static_assert(registry::index("set_target") == registry::index_of<set_target>());
static_assert(registry::index("bogus") == registry::unknown);

BC_AUTO_TEST_CASE(sl_registry__commands__expected)
{
    BC_REQUIRE_EQUAL(registry::commands().at(registry::index_of<submit_share>()), "submit_share");
    BC_REQUIRE_EQUAL(registry::identifiers().at(registry::index_of<submit_share>()), identifiers::submit_share);
}

BC_AUTO_TEST_CASE(sl_registry__to_any__unknown__empty)
{
    BC_REQUIRE(!registry::to_any(registry::unknown, capnp::struct_reader{}));
}

BC_AUTO_TEST_CASE(sl_registry__to_any__null_member__defaults)
{
    const auto message = registry::to_any(registry::index_of<share_response>(), capnp::struct_reader{}).get<const share_response>();
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->job_id, 0u);
    BC_REQUIRE(message->reason.empty());
}

BC_AUTO_TEST_CASE(sl_registry__to_any__null_hash__empty)
{
    BC_REQUIRE(!registry::to_any(registry::index_of<set_target>(), capnp::struct_reader{}));
}

BC_AUTO_TEST_CASE(sl_registry__to_frame__unknown__null)
{
    BC_REQUIRE(!registry::to_frame(registry::unknown, network::rpc::any_t{ to_shared(set_target{}) }, false));
}

BC_AUTO_TEST_CASE(sl_registry__to_frame__other_message_type__null)
{
    BC_REQUIRE(!registry::to_frame(registry::index_of<mining_job>(), network::rpc::any_t{ to_shared(set_target{}) }, false));
}

BC_AUTO_TEST_CASE(sl_registry__to_frame__prefixed__expected)
{
    const auto frame = registry::to_frame(registry::index_of<set_target>(), network::rpc::any_t{ to_shared(targeted()) }, true);
    BC_REQUIRE(frame);
    BC_REQUIRE_EQUAL(*frame, vectors::set_target);
}

BC_AUTO_TEST_CASE(sl_registry__to_frame_data__unknown__false)
{
    data_chunk data(64, 0x00);
    BC_REQUIRE(!registry::to_frame(registry::unknown, network::rpc::any_t{ to_shared(set_target{}) }, false, data_slab{ data }));
}

BC_AUTO_TEST_CASE(sl_registry__to_frame_data__prefixed__expected)
{
    data_chunk data(vectors::set_target.size(), 0xff);
    BC_REQUIRE(registry::to_frame(registry::index_of<set_target>(), network::rpc::any_t{ to_shared(targeted()) }, true, data_slab{ data }));
    BC_REQUIRE_EQUAL(data, vectors::set_target);
}

BC_AUTO_TEST_SUITE_END()
