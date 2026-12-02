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

BC_AUTO_TEST_SUITE(sl_types_tests)

using namespace bc::system;
using namespace network::messages::sl;

// Stream of a struct of one pointer to the data, null if empty.
static data_chunk holder(const data_chunk& data)
{
    capnp::builder builder{};
    auto root = builder.root(0, 1);
    write_data(root, 0, data);
    return builder.stream();
}

BC_AUTO_TEST_CASE(sl_types__write_text__empty__null)
{
    capnp::builder builder{};
    auto root = builder.root(0, 1);
    write_text(root, 0, "");
    const auto stream = builder.stream();
    const capnp::message message{ stream };
    BC_REQUIRE(!message.root().has(0));
}

BC_AUTO_TEST_CASE(sl_types__write_text__text__round_trip)
{
    capnp::builder builder{};
    auto root = builder.root(0, 1);
    write_text(root, 0, "abc");
    const auto stream = builder.stream();
    const capnp::message message{ stream };
    BC_REQUIRE_EQUAL(read_text(message.root(), 0), "abc");
}

BC_AUTO_TEST_CASE(sl_types__write_data__empty__null)
{
    const auto stream = holder({});
    const capnp::message message{ stream };
    BC_REQUIRE(!message.root().has(0));
    BC_REQUIRE(read_data(message.root(), 0).empty());
}

BC_AUTO_TEST_CASE(sl_types__read_hash__not_hash_size__false)
{
    const auto stream = holder(data_chunk(33, 0x00));
    const capnp::message message{ stream };
    hash_digest out{};
    BC_REQUIRE(!read_hash(out, message.root(), 0));
}

BC_AUTO_TEST_CASE(sl_types__read_hash__null__false)
{
    const auto stream = holder({});
    const capnp::message message{ stream };
    hash_digest out{};
    BC_REQUIRE(!read_hash(out, message.root(), 0));
}

BC_AUTO_TEST_CASE(sl_types__write_hash__hash__round_trip)
{
    const auto hash = base16_array("0102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20");
    capnp::builder builder{};
    auto root = builder.root(0, 1);
    write_hash(root, 0, hash);
    const auto stream = builder.stream();
    const capnp::message message{ stream };
    hash_digest out{};
    BC_REQUIRE(read_hash(out, message.root(), 0));
    BC_REQUIRE_EQUAL(out, hash);
}

BC_AUTO_TEST_CASE(sl_types__read_hashes__partial_hash__false)
{
    const auto stream = holder(data_chunk(33, 0x00));
    const capnp::message message{ stream };
    hashes out{};
    BC_REQUIRE(!read_hashes(out, message.root(), 0));
}

BC_AUTO_TEST_CASE(sl_types__read_hashes__null__empty)
{
    const auto stream = holder({});
    const capnp::message message{ stream };
    hashes out{ null_hash };
    BC_REQUIRE(read_hashes(out, message.root(), 0));
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(sl_types__write_hashes__empty__null)
{
    capnp::builder builder{};
    auto root = builder.root(0, 1);
    write_hashes(root, 0, {});
    const auto stream = builder.stream();
    const capnp::message message{ stream };
    BC_REQUIRE(!message.root().has(0));
}

BC_AUTO_TEST_SUITE_END()
