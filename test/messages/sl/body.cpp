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

BC_AUTO_TEST_SUITE(sl_body_tests)

using namespace bc::system;
using namespace network::messages::sl;

constexpr size_t maximum = 1024 * 1024;

// Capnp stream of a message with the discriminant and member.
static data_chunk envelope(uint16_t identifier, const data_chunk& target)
{
    capnp::builder builder{};
    auto root = builder.root(envelope_data, envelope_pointers);
    root.set<uint16_t>(discriminant, identifier);
    root.init_struct(member, 0, 1).set_data(0, target);
    return builder.stream();
}

static size_t put(body::reader& reader, const data_chunk& data, code& ec)
{
    return reader.put({ data.data(), data.size() }, ec);
}

static frame stamped(size_t limit, bool exact)
{
    frame value{};
    value.maximum = limit;
    value.exact = exact;
    return value;
}

static frame written(const set_target& message)
{
    frame value{};
    value.message = network::rpc::any_t{ to_shared(message) };
    value.index = registry::index_of<set_target>();
    return value;
}

static set_target targeted()
{
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    message.target_id = 7u;
    return message;
}

static data_chunk bytes(const body::writer::out_buffer& out)
{
    const auto data = pointer_cast<const uint8_t>(out->first.data());
    return { data, std::next(data, out->first.size()) };
}

// reader (stream)

BC_AUTO_TEST_CASE(sl_body__reader__whole_message__done)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, vectors::set_target, ec);
    code finished{};
    reader.finish(finished);
    BC_REQUIRE(!ec);
    BC_REQUIRE(!finished);
    BC_REQUIRE(reader.done());
    BC_REQUIRE_EQUAL(used, vectors::set_target.size());
    BC_REQUIRE_EQUAL(value.index, registry::index_of<set_target>());
    BC_REQUIRE(value.payload.get<const set_target>());
}

BC_AUTO_TEST_CASE(sl_body__reader__partial_segment_table__none_used)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, base16_chunk("000000"), ec);
    code finished{};
    reader.finish(finished);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE(!reader.done());
    BC_REQUIRE(finished);
}

BC_AUTO_TEST_CASE(sl_body__reader__partial_message__none_used_then_message)
{
    const data_chunk head{ vectors::set_target.begin(), std::next(vectors::set_target.begin(), 10) };
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto first = put(reader, head, ec);
    const auto done_first = reader.done();
    const auto second = put(reader, vectors::set_target, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(first, 0u);
    BC_REQUIRE(!done_first);
    BC_REQUIRE_EQUAL(second, vectors::set_target.size());
    BC_REQUIRE(reader.done());
    BC_REQUIRE(value.payload.get<const set_target>());
}

BC_AUTO_TEST_CASE(sl_body__reader__trailing_bytes__message_used)
{
    const auto data = splice(vectors::set_target, base16_chunk("0000000000000000"));
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, data, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(reader.done());
    BC_REQUIRE_EQUAL(used, vectors::set_target.size());
    BC_REQUIRE(value.payload.get<const set_target>());
}

BC_AUTO_TEST_CASE(sl_body__reader__excess_segments__invalid_heading)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, base16_chunk("0002000000000000"), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_heading);
}

BC_AUTO_TEST_CASE(sl_body__reader__length_exceeds_maximum__oversized)
{
    auto value = stamped(8, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, vectors::set_target, ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::oversized_payload);
}

BC_AUTO_TEST_CASE(sl_body__reader__multiple_segments__invalid_message)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, base16_chunk("0100000001000000010000000000000000000000000000000000000000000000"), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_message);
}

BC_AUTO_TEST_CASE(sl_body__reader__faulted_envelope__invalid_message)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, base16_chunk("00000000010000000300000000000000"), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_message);
}

BC_AUTO_TEST_CASE(sl_body__reader__invalid_member__invalid_message)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, envelope(identifiers::set_target, data_chunk(31, 0x00)), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_message);
}

BC_AUTO_TEST_CASE(sl_body__reader__unknown_discriminant__done_unregistered)
{
    const auto stream = envelope(9, data_chunk(32, 0x00));
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, stream, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(reader.done());
    BC_REQUIRE_EQUAL(used, stream.size());
    BC_REQUIRE_EQUAL(value.identifier, 9u);
    BC_REQUIRE_EQUAL(value.index, registry::unknown);
    BC_REQUIRE(!value.payload);
}

// reader (exact)

BC_AUTO_TEST_CASE(sl_body__reader_exact__whole_message__done)
{
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, vectors::register_request, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(reader.done());
    BC_REQUIRE_EQUAL(used, vectors::register_request.size());
    BC_REQUIRE(value.payload.get<const register_request>());
}

BC_AUTO_TEST_CASE(sl_body__reader_exact__empty__none_used)
{
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, {}, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE(!reader.done());
}

BC_AUTO_TEST_CASE(sl_body__reader_exact__partial_segment_table__invalid_heading)
{
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, base16_chunk("000000"), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_heading);
}

BC_AUTO_TEST_CASE(sl_body__reader_exact__partial_message__invalid_heading)
{
    const data_chunk head{ vectors::register_request.begin(), std::next(vectors::register_request.begin(), 10) };
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, head, ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_heading);
}

BC_AUTO_TEST_CASE(sl_body__reader_exact__trailing_bytes__invalid_heading)
{
    const auto data = splice(vectors::register_request, base16_chunk("0000000000000000"));
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, data, ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_heading);
}

BC_AUTO_TEST_CASE(sl_body__reader_exact__length_prefixed__invalid_heading)
{
    const auto size = possible_narrow_cast<uint32_t>(vectors::register_request.size());
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, splice(to_big_endian(size), vectors::register_request), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_heading);
}

BC_AUTO_TEST_CASE(sl_body__reader_exact__exceeds_maximum__oversized)
{
    auto value = stamped(8, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, vectors::register_request, ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::oversized_payload);
}

// writer

BC_AUTO_TEST_CASE(sl_body__writer__message__stream)
{
    auto value = written(targeted());
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    const auto buffer = writer.get(ec);
    const auto more = writer.get(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(writer.done());
    BC_REQUIRE(buffer.has_value());
    BC_REQUIRE_EQUAL(buffer->first.size(), vectors::set_target.size());
    BC_REQUIRE(!more.has_value());
    BC_REQUIRE_EQUAL(*value.data, vectors::set_target);
}

BC_AUTO_TEST_CASE(sl_body__writer__buffer__stream_in_buffer)
{
    http::flat_buffer buffer{ 64 * 1024 };
    auto value = written(targeted());
    value.size = network::messages::sl::size(targeted());
    value.buffer = &buffer;
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    const auto out = writer.get(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(!value.data);
    BC_REQUIRE(out.has_value());
    BC_REQUIRE(!out->second);
    BC_REQUIRE_EQUAL(bytes(out), vectors::set_target);
}

BC_AUTO_TEST_CASE(sl_body__writer__buffer_below_stream__stream_in_data)
{
    http::flat_buffer buffer{ 8 };
    auto value = written(targeted());
    value.size = network::messages::sl::size(targeted());
    value.buffer = &buffer;
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(value.data);
    BC_REQUIRE_EQUAL(*value.data, vectors::set_target);
}

BC_AUTO_TEST_CASE(sl_body__writer__buffer_unsized__stream_in_data)
{
    http::flat_buffer buffer{ 64 * 1024 };
    auto value = written(targeted());
    value.buffer = &buffer;
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(value.data);
    BC_REQUIRE_EQUAL(*value.data, vectors::set_target);
}

BC_AUTO_TEST_CASE(sl_body__writer__unregistered__bad_value)
{
    auto value = written(set_target{});
    value.index = registry::unknown;
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    BC_REQUIRE(ec);
    BC_REQUIRE(!value.data);
}

BC_AUTO_TEST_SUITE_END()
