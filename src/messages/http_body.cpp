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
#include <bitcoin/network/messages/http_body.hpp>

#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace http {

using namespace network::error;
    
// http::body::reader
// ----------------------------------------------------------------------------

void body::reader::init(const length_type& length, code& ec) NOEXCEPT
{
    // Header is unread at construct, so this must be deferred until init.
    assign_reader(header_, value_);

    std::visit(overload
    {
        [&](std::monostate&) NOEXCEPT
        {
            ec = to_http_code(http_error_t::end_of_stream);
        },
        [&](detect_reader&) NOEXCEPT
        {
            length_ = length;
            ec.clear();
        },
        [&](file_reader& read) NOEXCEPT
        {
            if (!value_.get<file_value>().is_open())
            {
                ec = error::bad_stream;
                return;
            }

            try
            {
                read.init(length, ec);
            }
            catch (...)
            {
                ec = to_http_code(http_error_t::end_of_stream);
            }
        },
        [&](auto& read) NOEXCEPT
        {
            try
            {
                read.init(length, ec);
            }
            catch (...)
            {
                ec = to_http_code(http_error_t::end_of_stream);
            }
        }
    }, reader_);
}

size_t body::reader::put(const buffer_type& buffer, code& ec) NOEXCEPT
{
    return std::visit(overload
    {
        [&](std::monostate&) NOEXCEPT
        {
            ec = to_http_code(http_error_t::end_of_stream);
            return size_t{};
        },
        [&](detect_reader&) NOEXCEPT
        {
            return detect(buffer, ec);
        },
        [&](auto& read) NOEXCEPT
        {
            try
            {
                return read.put(buffer, ec);
            }
            catch (...)
            {
                ec = to_http_code(http_error_t::end_of_stream);
                return size_t{};
            }
        }
    }, reader_);
}

void body::reader::finish(code& ec) NOEXCEPT
{
    std::visit(overload
    {
        [&](std::monostate&) NOEXCEPT
        {
            // Called at parser finish (without a body) and must succeed.
            ec = {};
        },
        [&](detect_reader&) NOEXCEPT
        {
            value_ = empty_value{};
            ec.clear();
        },
        [&](auto& read) NOEXCEPT
        {
            try
            {
                read.finish(ec);
            }
            catch (...)
            {
                ec = to_http_code(http_error_t::end_of_stream);
            }
        }
    }, reader_);

    // A framed body is complete, so incomplete json cannot need more.
    if (!streamed_ && ec == http_error_t::need_more)
        ec = to_json_code(json_error_t::json_incomplete);
}

// An untyped body that opens an object or array is json, otherwise text.
size_t body::reader::detect(const buffer_type& buffer, code& ec) NOEXCEPT
{
    if (is_zero(buffer.size()))
    {
        ec.clear();
        return zero;
    }

    const auto first = *system::pointer_cast<const char>(buffer.data());
    if ((first == '{') || (first == '['))
    {
        header_.set(field::content_type,
            from_media_type(media_type::application_json));
        value_ = json_value{};
    }
    else
    {
        header_.set(field::content_type,
            from_media_type(media_type::text_plain));
        value_ = string_value{};
    }

    init(length_, ec);
    return ec ? zero : put(buffer, ec);
}

// http::body::writer
// ----------------------------------------------------------------------------
    
void body::writer::init(code& ec) NOEXCEPT
{
    std::visit(overload
    {
        [&] (std::monostate&) NOEXCEPT
        {
            ec = {};
        },
        [&](auto& write) NOEXCEPT
        {
            try
            {
                write.init(ec);
            }
            catch (...)
            {
                ec = to_http_code(http_error_t::end_of_stream);
            }
        }
    }, writer_);
}

body::writer::out_buffer body::writer::get(code& ec) NOEXCEPT
{
    return std::visit(overload
    {
        [&] (std::monostate&) NOEXCEPT
        {
            ec = to_http_code(http_error_t::end_of_stream);
            return out_buffer{};
        },
        [&](auto& write) NOEXCEPT
        {
            try
            {
                return write.get(ec);
            }
            catch (...)
            {
                ec = to_http_code(http_error_t::end_of_stream);
                return out_buffer{};
            }
        }
    }, writer_);
}

} // namespace http
} // namespace network
} // namespace libbitcoin
