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

// The message of a framed vector (without its prefix).
static data_chunk unprefixed(const data_chunk& framed)
{
    return { std::next(framed.begin(), body::prefix), framed.end() };
}

// Capnp stream of a message with the discriminant and member.
static data_chunk envelope(uint16_t identifier, const data_chunk& target)
{
    capnp::builder builder{};
    auto root = builder.root(envelope_data, envelope_pointers);
    root.set<uint16_t>(discriminant, identifier);
    root.init_struct(member, 0, 1).set_data(0, target);
    return builder.stream();
}

static data_chunk framed(const data_chunk& stream)
{
    const auto size = possible_narrow_cast<uint32_t>(stream.size());
    return splice(to_big_endian(size), stream);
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

static frame written(const set_target& message, bool exact)
{
    frame value{};
    value.message = network::rpc::any_t{ to_shared(message) };
    value.index = registry::index_of<set_target>();
    value.exact = exact;
    return value;
}

static data_chunk bytes(const body::writer::out_buffer& out)
{
    const auto data = pointer_cast<const uint8_t>(out->first.data());
    return { data, std::next(data, out->first.size()) };
}

// reader (stream)

BC_AUTO_TEST_CASE(sl_body__reader__whole_frame__done)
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

BC_AUTO_TEST_CASE(sl_body__reader__partial_prefix__none_used)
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

BC_AUTO_TEST_CASE(sl_body__reader__partial_message__prefix_used_then_message)
{
    const data_chunk head{ vectors::set_target.begin(), std::next(vectors::set_target.begin(), 10) };
    const data_chunk tail{ std::next(vectors::set_target.begin(), body::prefix), vectors::set_target.end() };
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto first = put(reader, head, ec);
    const auto done_first = reader.done();
    const auto second = put(reader, tail, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(first, body::prefix);
    BC_REQUIRE(!done_first);
    BC_REQUIRE_EQUAL(second, tail.size());
    BC_REQUIRE(reader.done());
    BC_REQUIRE(value.payload.get<const set_target>());
}

BC_AUTO_TEST_CASE(sl_body__reader__zero_length__invalid_heading)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, base16_chunk("00000000"), ec);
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

BC_AUTO_TEST_CASE(sl_body__reader__trailing_word__invalid_message)
{
    const auto stream = splice(unprefixed(vectors::set_target), base16_chunk("0000000000000000"));
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, framed(stream), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_message);
}

BC_AUTO_TEST_CASE(sl_body__reader__malformed_stream__invalid_message)
{
    auto value = stamped(maximum, false);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, framed(base16_chunk("0500000000000000")), ec);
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
    const auto used = put(reader, framed(base16_chunk("00000000010000000300000000000000")), ec);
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
    const auto used = put(reader, framed(envelope(identifiers::set_target, data_chunk(31, 0x00))), ec);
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
    const auto used = put(reader, framed(stream), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(reader.done());
    BC_REQUIRE_EQUAL(used, stream.size() + body::prefix);
    BC_REQUIRE_EQUAL(value.identifier, 9u);
    BC_REQUIRE_EQUAL(value.index, registry::unknown);
    BC_REQUIRE(!value.payload);
}

// reader (exact)

BC_AUTO_TEST_CASE(sl_body__reader_exact__unprefixed__done)
{
    const auto stream = unprefixed(vectors::register_request);
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, stream, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(reader.done());
    BC_REQUIRE_EQUAL(used, stream.size());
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

BC_AUTO_TEST_CASE(sl_body__reader_exact__prefixed__invalid_message)
{
    auto value = stamped(maximum, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, vectors::register_request, ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::invalid_message);
}

BC_AUTO_TEST_CASE(sl_body__reader_exact__exceeds_maximum__oversized)
{
    auto value = stamped(8, true);
    body::reader reader{ value };
    code ec{};
    reader.init({}, ec);
    const auto used = put(reader, unprefixed(vectors::register_request), ec);
    BC_REQUIRE(ec);
    BC_REQUIRE_EQUAL(used, 0u);
    BC_REQUIRE_EQUAL(value.fault, network::error::oversized_payload);
}

// writer

BC_AUTO_TEST_CASE(sl_body__writer__stream__prefixed)
{
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    auto value = written(message, false);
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

BC_AUTO_TEST_CASE(sl_body__writer__exact__unprefixed)
{
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    auto value = written(message, true);
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(*value.data, unprefixed(vectors::set_target));
}

BC_AUTO_TEST_CASE(sl_body__writer__buffer__prefixed_in_buffer)
{
    http::flat_buffer buffer{ 64 * 1024 };
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    auto value = written(message, false);
    value.size = network::messages::sl::size(message);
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

BC_AUTO_TEST_CASE(sl_body__writer_exact__buffer__unprefixed_in_buffer)
{
    http::flat_buffer buffer{ 64 * 1024 };
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    auto value = written(message, true);
    value.size = network::messages::sl::size(message);
    value.buffer = &buffer;
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    const auto out = writer.get(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(!value.data);
    BC_REQUIRE(out.has_value());
    BC_REQUIRE_EQUAL(bytes(out), unprefixed(vectors::set_target));
}

BC_AUTO_TEST_CASE(sl_body__writer__buffer_below_stream__stream_in_data)
{
    http::flat_buffer buffer{ body::prefix };
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    auto value = written(message, false);
    value.size = network::messages::sl::size(message);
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
    set_target message{};
    message.target = base16_array("0000000000000000000000000000000000000000000000000000000000000100");
    auto value = written(message, false);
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
    auto value = written(set_target{}, false);
    value.index = registry::unknown;
    body::writer writer{ value };
    code ec{};
    writer.init(ec);
    BC_REQUIRE(ec);
    BC_REQUIRE(!value.data);
}

BC_AUTO_TEST_SUITE_END()
