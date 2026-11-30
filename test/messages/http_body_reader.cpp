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
#include "../test.hpp"

////#if defined(HAVE_SLOW_TESTS)

using namespace http;
using namespace network::http;

struct accessor
  : public body::reader
{
    // Forwarding constructor required because base is explicit and templated.
    template <bool IsRequest>
    accessor(http::header<IsRequest>& header,
        body::value_type& value, bool streamed=false) NOEXCEPT
      : base(header, value, streamed)
    {
    }

    using base = body::reader;
    using base::reader_;
};

BC_AUTO_TEST_SUITE(http_body_reader_tests)

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_bogus__empty_reader)
{
    request_header header{};
    header.set(http::field::content_type, "bogus");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<empty_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_no_content_type__detect_reader)
{
    request_header header{};
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(std::holds_alternative<detect_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__put__no_content_type_hex__string_text_plain)
{
    const std::string_view text{ "0200" };
    request_header header{};
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ text.size() };
    code ec{};
    reader.init(length, ec);
    reader.put({ text.data(), text.size() }, ec);
    reader.finish(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(header[http::field::content_type], "text/plain");
    BC_REQUIRE(value.contains<string_value>());
    BC_REQUIRE_EQUAL(value.get<string_value>(), text);
}

BC_AUTO_TEST_CASE(http_body_reader__put__no_content_type_json_array__json_application_json)
{
    const std::string_view text{ R"(["0200"])" };
    request_header header{};
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ text.size() };
    code ec{};
    reader.init(length, ec);
    reader.put({ text.data(), text.size() }, ec);
    reader.finish(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(header[http::field::content_type], "application/json");
    BC_REQUIRE(value.contains<json_value>());
    BC_REQUIRE(value.get<json_value>().model.is_array());
}

BC_AUTO_TEST_CASE(http_body_reader__finish__no_content_type_no_body__empty_value)
{
    request_header header{};
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ zero };
    code ec{};
    reader.init(length, ec);
    reader.finish(ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(value.contains<empty_value>());
}

BC_AUTO_TEST_CASE(http_body_reader__init__string_body_bogus__string_reader)
{
    request_header header{};
    header.set(http::field::content_type, "bogus");
    body::value_type value{};
    value = string_body::value_type{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<string_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_plain_application_json__constructs_json_reader)
{
    request_header header{};
    header.set(http::field::content_type, "application/json");
    body::value_type value{};
    value.plain_json = true;
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<json_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_not_plain_application_json__constructs_rpc_reader)
{
    request_header header{};
    header.set(http::field::content_type, "application/json");
    body::value_type value{};
    value.plain_json = false;
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<rpc::reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__rpc_post_post_text_plain__constructs_rpc_reader)
{
    request_header header{};
    header.method(http::verb::post);
    header.set(http::field::content_type, "text/plain");
    body::value_type value{};
    value.rpc_post = true;
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<rpc::reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__rpc_post_post_no_content_type__constructs_rpc_reader)
{
    request_header header{};
    header.method(http::verb::post);
    body::value_type value{};
    value.rpc_post = true;
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<rpc::reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__rpc_post_post_application_json_rpc__constructs_rpc_reader)
{
    request_header header{};
    header.method(http::verb::post);
    header.set(http::field::content_type, "application/json-rpc");
    body::value_type value{};
    value.rpc_post = true;
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<rpc::reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__rpc_post_get_application_octet_stream__constructs_data_reader)
{
    request_header header{};
    header.method(http::verb::get);
    header.set(http::field::content_type, "application/octet-stream");
    body::value_type value{};
    value.rpc_post = true;
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<data_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__not_rpc_post_post_text_plain__constructs_string_reader)
{
    request_header header{};
    header.method(http::verb::post);
    header.set(http::field::content_type, "text/plain");
    body::value_type value{};
    value.rpc_post = false;
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<string_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_application_octet_stream__constructs_data_reader)
{
    request_header header{};
    header.set(http::field::content_type, "application/octet-stream");
    header.set(http::field::content_disposition, "bogus");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<data_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_application_octet_stream_with_attachment__file_reader_bad_file_descriptor)
{
    request_header header{};
    header.set(http::field::content_type, "application/octet-stream");
    header.set(http::field::content_disposition, "filename=somenonsense.jpg");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<file_reader>(reader.reader_));
    BC_REQUIRE(ec == error::bad_stream);
}

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_application_octet_stream_with_dirty_attachment__file_reader_bad_file_descriptor)
{
    request_header header{};
    header.set(http::field::content_type, "application/octet-stream");
    header.set(http::field::content_disposition, "dirty 42; filename* = somenonsense.jpg; some other nonsense");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<file_reader>(reader.reader_));
    BC_REQUIRE(ec == error::bad_stream);
}

BC_AUTO_TEST_CASE(http_body_reader__init__default_body_text_plain__constructs_string_reader)
{
    request_header header{};
    header.set(http::field::content_type, "text/plain");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(std::holds_alternative<string_reader>(reader.reader_));
}

BC_AUTO_TEST_CASE(http_body_reader__finish__complete_rpc__success)
{
    const std::string_view text{ R"({"jsonrpc":"2.0","id":1,"method":"x","params":[]})" };
    const io::const_buffer buffer{ text.data(), text.size() };
    request_header header{};
    header.set(http::field::content_type, "application/json");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(reader.put(buffer, ec), text.size());
    BC_REQUIRE(!ec);

    reader.finish(ec);
    BC_REQUIRE(!ec);
}

BC_AUTO_TEST_CASE(http_body_reader__finish__incomplete_rpc__incomplete)
{
    const std::string_view text{ R"({"id":1)" };
    const io::const_buffer buffer{ text.data(), text.size() };
    request_header header{};
    header.set(http::field::content_type, "application/json");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(reader.put(buffer, ec), text.size());
    BC_REQUIRE(!ec);

    reader.finish(ec);
    BC_REQUIRE(ec == error::to_json_code(error::json_error_t::json_incomplete));
}

BC_AUTO_TEST_CASE(http_body_reader__finish__number_rpc__incomplete)
{
    const std::string_view text{ "1" };
    const io::const_buffer buffer{ text.data(), text.size() };
    request_header header{};
    header.set(http::field::content_type, "application/json");
    body::value_type value{};
    accessor reader(header, value);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(reader.put(buffer, ec), text.size());
    BC_REQUIRE(!ec);

    reader.finish(ec);
    BC_REQUIRE(ec == error::to_json_code(error::json_error_t::json_incomplete));
}

BC_AUTO_TEST_CASE(http_body_reader__finish__incomplete_rpc_streamed__need_more)
{
    const std::string_view text{ R"({"id":1)" };
    const io::const_buffer buffer{ text.data(), text.size() };
    request_header header{};
    header.set(http::field::content_type, "application/json");
    body::value_type value{};
    accessor reader(header, value, true);
    length_type length{ max_size_t };
    code ec{};
    reader.init(length, ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE_EQUAL(reader.put(buffer, ec), text.size());
    BC_REQUIRE(!ec);

    reader.finish(ec);
    BC_REQUIRE(ec == error::http_error_t::need_more);
}

BC_AUTO_TEST_CASE(http_body_reader__finish__parsed_content_length_incomplete_rpc__incomplete)
{
    const std::string_view text
    {
        "POST / HTTP/1.1\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: 7\r\n"
        "\r\n"
        R"({"id":1)"
    };

    const io::const_buffer buffer{ text.data(), text.size() };
    http::parser<true, body> parser{};
    code ec{};
    const auto header = parser.put(buffer, ec);
    const auto rest = text.substr(header);
    parser.put(io::const_buffer{ rest.data(), rest.size() }, ec);

    BC_REQUIRE(ec == error::to_json_code(error::json_error_t::json_incomplete));
}

BC_AUTO_TEST_CASE(http_body_reader__finish__parsed_chunked_incomplete_rpc__incomplete)
{
    const std::string_view text
    {
        "POST / HTTP/1.1\r\n"
        "Content-Type: application/json\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "7\r\n"
        R"({"id":1)" "\r\n"
        "0\r\n"
        "\r\n"
    };

    const io::const_buffer buffer{ text.data(), text.size() };
    http::parser<true, body> parser{};
    code ec{};
    const auto header = parser.put(buffer, ec);
    const auto rest = text.substr(header);
    parser.put(io::const_buffer{ rest.data(), rest.size() }, ec);

    BC_REQUIRE(ec == error::to_json_code(error::json_error_t::json_incomplete));
}

BC_AUTO_TEST_SUITE_END()

///#endif // HAVE_SLOW_TESTS
