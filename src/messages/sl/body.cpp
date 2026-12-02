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
#include <bitcoin/network/messages/sl/body.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/sl/registry.hpp>
#include <bitcoin/network/messages/sl/sl.hpp>

namespace libbitcoin {
namespace network {
namespace messages {
namespace sl {

using namespace system;

BC_PUSH_WARNING(NO_UNGUARDED_POINTERS)
BC_PUSH_WARNING(NO_POINTER_ARITHMETIC)

// sl::body::reader
// ----------------------------------------------------------------------------
// Reader parses at most one message per read, taking the prefix and then the
// message once each is buffered whole by caller. Fault member carries parse
// failure detail (returned code is generic).

static size_t set_fault(frame& value, const code& fault,
    code& ec) NOEXCEPT
{
    value.fault = fault;
    ec = error::to_http_code(error::http_error_t::bad_value);
    return {};
}

void body::reader::init(const http::length_type&, code& ec) NOEXCEPT
{
    need_ = value_.exact ? zero : prefix;
    headed_ = value_.exact;
    done_ = false;
    value_.fault = error::success;
    value_.identifier = {};
    value_.index = registry::unknown;
    value_.payload.reset();
    ec = {};
}

// private
bool body::reader::accept(const std::span<const uint8_t>& stream,
    code& ec) NOEXCEPT
{
    const capnp::message message{ stream };
    if (!message || message.segments() != one ||
        message.size() != stream.size())
    {
        set_fault(value_, error::invalid_message, ec);
        return false;
    }

    const auto envelope = message.root();
    value_.identifier = envelope.get<uint16_t>(discriminant);
    value_.index = registry::index(value_.identifier);
    if (value_.index != registry::unknown)
        value_.payload = registry::to_any(value_.index,
            envelope.get_struct(member));

    if (!message || (value_.index != registry::unknown && !value_.payload))
    {
        set_fault(value_, error::invalid_message, ec);
        return false;
    }

    need_ = zero;
    done_ = true;
    return true;
}

size_t body::reader::put(const buffer_type& buffer, code& ec) NOEXCEPT
{
    auto data = pointer_cast<const uint8_t>(buffer.data());
    auto size = buffer.size();
    size_t used{};
    ec = {};

    if (value_.exact)
    {
        if (is_zero(size))
            return zero;

        if (size > value_.maximum)
            return set_fault(value_, error::oversized_payload, ec);

        return accept({ data, size }, ec) ? size : zero;
    }

    if (!headed_)
    {
        if (size < prefix)
            return zero;

        const auto length = unsafe_from_big_endian<uint32_t>(data);
        if (is_zero(length))
            return set_fault(value_, error::invalid_heading, ec);

        if (length > value_.maximum)
            return set_fault(value_, error::oversized_payload, ec);

        used = prefix;
        data = std::next(data, used);
        size -= used;
        headed_ = true;
        need_ = length;
    }

    // The message is parsed in place (buffered by the caller).
    if (size < need_)
        return used;

    const auto length = need_;
    return accept({ data, length }, ec) ? used + length : zero;
}

void body::reader::finish(code& ec) NOEXCEPT
{
    ec = done_ ? code{ error::success } :
        error::to_http_code(error::http_error_t::need_more);
}

bool body::reader::done() const NOEXCEPT
{
    return done_;
}

// sl::body::writer
// ----------------------------------------------------------------------------
// Writer translates typed message to its capnp stream, prefixed unless exact.

void body::writer::init(code& ec) NOEXCEPT
{
    done_ = false;
    const auto stream = registry::to_frame(value_.index, value_.message);
    if (!stream || stream->size() > max_uint32)
    {
        ec = error::to_http_code(error::http_error_t::bad_value);
        return;
    }

    if (value_.exact)
    {
        value_.data = stream;
    }
    else
    {
        const auto size = possible_narrow_cast<uint32_t>(stream->size());
        value_.data = to_shared(splice(to_big_endian(size), *stream));
    }

    bytes_ = { value_.data->data(), value_.data->size() };
    ec = error::success;
}

body::writer::out_buffer body::writer::get(code& ec) NOEXCEPT
{
    ec = {};

    if (done_)
        return {};

    done_ = true;
    return out_buffer{ std::make_pair(bytes_, false) };
}

bool body::writer::done() const NOEXCEPT
{
    return done_;
}

BC_POP_WARNING()
BC_POP_WARNING()

} // namespace sl
} // namespace messages
} // namespace network
} // namespace libbitcoin
