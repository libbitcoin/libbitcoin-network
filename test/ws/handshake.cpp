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

BC_AUTO_TEST_SUITE(ws_handshake_tests)

using namespace network::http;

static request_header make_request()
{
    request_header request{ verb::get, "/", version_1_1 };
    request.set(field::host, "example.com");
    request.set(field::connection, "Upgrade");
    request.set(field::upgrade, "websocket");
    request.set(field::sec_websocket_key, "dGhlIHNhbXBsZSBub25jZQ==");
    request.set(field::sec_websocket_version, "13");
    return request;
}

BC_AUTO_TEST_CASE(handshake__accept__rfc_request__switching_protocols)
{
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, make_request()), error::success);
    BC_REQUIRE(response.result() == status::switching_protocols);
    BC_REQUIRE_EQUAL(response[field::upgrade], "websocket");
    BC_REQUIRE_EQUAL(response[field::connection], "Upgrade");
    BC_REQUIRE_EQUAL(response[field::sec_websocket_accept], "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
}

BC_AUTO_TEST_CASE(handshake__accept__token_lists__switching_protocols)
{
    auto request = make_request();
    request.set(field::connection, "keep-alive, UPGRADE");
    request.set(field::upgrade, "h2c, WebSocket");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::success);
    BC_REQUIRE(response.result() == status::switching_protocols);
}

BC_AUTO_TEST_CASE(handshake__accept__no_protocol__no_subprotocol)
{
    auto request = make_request();
    request.set(field::sec_websocket_protocol, "stratum-local");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::success);
    BC_REQUIRE(response.result() == status::switching_protocols);
    BC_REQUIRE(response.find(field::sec_websocket_protocol) == response.end());
}

BC_AUTO_TEST_CASE(handshake__accept__protocol_not_offered__no_subprotocol)
{
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, make_request(), "stratum-local"), error::success);
    BC_REQUIRE(response.result() == status::switching_protocols);
    BC_REQUIRE(response.find(field::sec_websocket_protocol) == response.end());
}

BC_AUTO_TEST_CASE(handshake__accept__protocol_offered__subprotocol)
{
    auto request = make_request();
    request.set(field::sec_websocket_protocol, "stratum-local");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request, "stratum-local"), error::success);
    BC_REQUIRE(response.result() == status::switching_protocols);
    BC_REQUIRE_EQUAL(response[field::sec_websocket_protocol], "stratum-local");
}

BC_AUTO_TEST_CASE(handshake__accept__protocol_in_list__subprotocol)
{
    auto request = make_request();
    request.set(field::sec_websocket_protocol, "chat,  stratum-local ,superchat");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request, "stratum-local"), error::success);
    BC_REQUIRE_EQUAL(response[field::sec_websocket_protocol], "stratum-local");
}

BC_AUTO_TEST_CASE(handshake__accept__protocol_in_repeated_field__subprotocol)
{
    auto request = make_request();
    request.set(field::sec_websocket_protocol, "chat");
    request.insert(field::sec_websocket_protocol, "stratum-local");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request, "stratum-local"), error::success);
    BC_REQUIRE_EQUAL(response[field::sec_websocket_protocol], "stratum-local");
}

BC_AUTO_TEST_CASE(handshake__accept__protocol_differs_in_case__no_subprotocol)
{
    auto request = make_request();
    request.set(field::sec_websocket_protocol, "Stratum-Local");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request, "stratum-local"), error::success);
    BC_REQUIRE(response.find(field::sec_websocket_protocol) == response.end());
}

BC_AUTO_TEST_CASE(handshake__accept__http_1_0__bad_http_version)
{
    auto request = make_request();
    request.version(version_1_0);
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::bad_http_version);
    BC_REQUIRE(response.result() == status::bad_request);
    BC_REQUIRE_EQUAL(response.body(), code{ error::bad_http_version }.message());
}

BC_AUTO_TEST_CASE(handshake__accept__post__websocket_bad_method)
{
    auto request = make_request();
    request.method(verb::post);
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::websocket_bad_method);
    BC_REQUIRE(response.result() == status::bad_request);
}

BC_AUTO_TEST_CASE(handshake__accept__zero_content_length__switching_protocols)
{
    auto request = make_request();
    request.content_length(zero);
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::success);
    BC_REQUIRE(response.result() == status::switching_protocols);
}

BC_AUTO_TEST_CASE(handshake__accept__content_length__unexpected_body)
{
    auto request = make_request();
    request.content_length(one);
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::unexpected_body);
    BC_REQUIRE(response.result() == status::bad_request);
    BC_REQUIRE_EQUAL(response.body(), code{ error::unexpected_body }.message());
}

BC_AUTO_TEST_CASE(handshake__accept__chunked__unexpected_body)
{
    auto request = make_request();
    request.chunked(true);
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::unexpected_body);
    BC_REQUIRE(response.result() == status::bad_request);
}

BC_AUTO_TEST_CASE(handshake__accept__repeated_host__bad_request)
{
    auto request = make_request();
    request.insert(field::host, "example.org");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::bad_request);
    BC_REQUIRE(response.result() == status::bad_request);
}

BC_AUTO_TEST_CASE(handshake__accept__missing_fields__expected_errors)
{
    ws::response response{};
    auto request = make_request();
    request.erase(field::host);
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::no_host);

    request = make_request();
    request.erase(field::connection);
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::no_connection);

    request = make_request();
    request.erase(field::upgrade);
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::no_upgrade);

    request = make_request();
    request.erase(field::sec_websocket_key);
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::no_sec_key);

    request = make_request();
    request.erase(field::sec_websocket_version);
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::no_sec_version);
    BC_REQUIRE(response.result() == status::bad_request);
}

BC_AUTO_TEST_CASE(handshake__accept__wrong_tokens__expected_errors)
{
    ws::response response{};
    auto request = make_request();
    request.set(field::connection, "keep-alive");
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::no_connection_upgrade);

    request = make_request();
    request.set(field::upgrade, "h2c");
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::no_upgrade_websocket);

    request = make_request();
    request.set(field::sec_websocket_key, "dGhlIHNhbXBsZSBub25jZQ===");
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::bad_sec_key);
}

BC_AUTO_TEST_CASE(handshake__accept__version_8__upgrade_required)
{
    auto request = make_request();
    request.set(field::sec_websocket_version, "8");
    ws::response response{};
    BC_REQUIRE_EQUAL(ws::accept(response, request), error::bad_sec_version);
    BC_REQUIRE(response.result() == status::upgrade_required);
    BC_REQUIRE_EQUAL(response[field::sec_websocket_version], "13");
}

BC_AUTO_TEST_SUITE_END()
