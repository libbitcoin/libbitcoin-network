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
#include "../messages/sl/vectors.hpp"

#include <future>

BC_AUTO_TEST_SUITE(channel_sl_tests)

using namespace std::chrono_literals;
using system::data_chunk;
using system::base16_chunk;
using system::pointer_cast;
using namespace network::messages::sl;

static const network::settings sl_settings{ test::network_settings() };
static const channel_sl::options_t sl_options{ "test" };

struct credentialed_sl_options
  : channel_sl::options_t
{
    credentialed_sl_options() NOEXCEPT
      : channel_sl::options_t("test")
    {
        credentials.emplace_back("test:42");
    }
};

static const credentialed_sl_options credentialed_sl{};

// The response to registration, as in the register_response vector.
static register_response accepted() NOEXCEPT
{
    register_response out{};
    out.status = register_status::accepted;
    out.server_identity = "pool01";
    out.server_agent = "ready";
    out.network_magic = 0xd9b4bef9u;
    out.session_extranonce = base16_chunk("01020304");
    return out;
}

template <typename Value>
static Value await(std::promise<Value>& promise) NOEXCEPT
{
    auto future = promise.get_future();
    BC_REQUIRE(future.wait_for(5s) == std::future_status::ready);
    return future.get();
}

// A channel accepted on loopback, answering registration with acceptance.
struct sl_channel_fixture
{
    DELETE_COPY_MOVE(sl_channel_fixture);

    sl_channel_fixture(
        const channel_sl::options_t& options=sl_options) NOEXCEPT
      : pool_(2), strand_(pool_.service().get_executor()), acceptor_(strand_),
        client_(client_service_), websocket_(client_)
    {
        const auto local = test::loopback();
        code ec{};
        acceptor_.open(io::tcp::of(local), ec);
        BC_REQUIRE(!ec);
        acceptor_.bind(local, ec);
        BC_REQUIRE(!ec);
        acceptor_.listen(ec);
        BC_REQUIRE(!ec);

        network::socket::parameters params
        {
            .maximum_request = 1'000'000,
            .minimum_buffer = settings::tcp_server{ "test" }.minimum_buffer,
            .maximum_buffer = settings::tcp_server{ "test" }.maximum_buffer
        };

        const auto server = std::make_shared<network::socket>(log_,
            pool_.service(), std::move(params));

        std::promise<code> accepted_socket{};
        server->accept(acceptor_, [&](const code& accept_ec) NOEXCEPT
        {
            accepted_socket.set_value(accept_ec);
        });

        client_.connect(acceptor_.local_endpoint(), ec);
        BC_REQUIRE(!ec);
        BC_REQUIRE_EQUAL(await(accepted_socket), error::success);

        channel_ = std::make_shared<channel_sl>(log_, server, 42,
            sl_settings, options);

        std::promise<code> started{};
        io::post(channel_->strand(), [&]() NOEXCEPT
        {
            channel_->subscribe_stop([&](const code& stop_ec) NOEXCEPT
            {
                stopped.set_value(stop_ec);
            }, [](const code&) NOEXCEPT {});

            channel_->subscribe<register_request>([&](const code& message_ec,
                const register_request::cptr& message) NOEXCEPT
            {
                if (message_ec)
                    return false;

                channel_->set_handshaked();
                channel_->send(accepted(), [](const code&) NOEXCEPT {});
                registered.set_value(message);
                return true;
            });

            channel_->subscribe<submit_share>([&](const code& message_ec,
                const submit_share::cptr& message) NOEXCEPT
            {
                if (message_ec)
                    return false;

                submitted.set_value(message);
                return true;
            });

            channel_->resume();
            started.set_value(error::success);
        });

        BC_REQUIRE_EQUAL(await(started), error::success);
    }

    ~sl_channel_fixture() NOEXCEPT
    {
        code ignore{};
        client_.close(ignore);
        channel_->stop(error::service_stopped);
        pool_.stop();
        BC_REQUIRE(pool_.join());
    }

    void upgrade() NOEXCEPT
    {
        BC_REQUIRE_EQUAL(websocket_.handshake("127.0.0.1", "/"), error::success);
    }

    void send(const data_chunk& data) NOEXCEPT
    {
        const auto text = pointer_cast<const char>(data.data());
        BC_REQUIRE_EQUAL(websocket_.write({ text, data.size() }, true), error::success);
    }

    void send_tcp(const data_chunk& data) NOEXCEPT
    {
        code ec{};
        io::write(client_, io::buffer(data.data(), data.size()), ec);
        BC_REQUIRE(!ec);
    }

    void send_text(const std::string& text) NOEXCEPT
    {
        code ec{};
        io::write(client_, io::buffer(text), ec);
        BC_REQUIRE(!ec);
    }

    data_chunk receive() NOEXCEPT
    {
        http::flat_buffer buffer{};
        BC_REQUIRE_EQUAL(websocket_.read(buffer), error::success);
        BC_REQUIRE(websocket_.binary());
        const auto data = pointer_cast<const uint8_t>(buffer.data().data());
        return { data, std::next(data, buffer.size()) };
    }

    data_chunk receive_tcp(size_t size) NOEXCEPT
    {
        code ec{};
        data_chunk data(size);
        io::read(client_, io::buffer(data.data(), data.size()), ec);
        BC_REQUIRE(!ec);
        return data;
    }

    http::status receive_status() NOEXCEPT
    {
        code ec{};
        http::flat_buffer buffer{};
        http::message<false, http::string_body> response{};
        http::read(client_, buffer, response, ec);
        BC_REQUIRE(!ec);
        return response.result();
    }

    std::promise<code> stopped{};
    std::promise<register_request::cptr> registered{};
    std::promise<submit_share::cptr> submitted{};

private:
    const logger log_{};
    threadpool pool_;
    io::strand strand_;
    io::acceptor acceptor_;
    io::context client_service_{};
    io::socket client_;
    ws::client<io::socket> websocket_;
    channel_sl::ptr channel_{};
};

// websocket

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__register_request__subscriber_notified, sl_channel_fixture)
{
    upgrade();
    send(vectors::register_request);
    const auto message = await(registered);
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->user_identity, "axe01");
    BC_REQUIRE_EQUAL(message->nominal_hash_rate, 500000000000u);
}

BC_FIXTURE_TEST_CASE(channel_sl__send__register_response__binary_frame, sl_channel_fixture)
{
    upgrade();
    send(vectors::register_request);
    BC_REQUIRE_EQUAL(receive(), vectors::register_response);
}

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__share_after_registration__subscriber_notified, sl_channel_fixture)
{
    upgrade();
    send(vectors::register_request);
    BC_REQUIRE_EQUAL(receive(), vectors::register_response);
    send(vectors::submit_share_server);
    const auto message = await(submitted);
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->share_id, 83u);
}

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__share_before_registration__subscriber_notified, sl_channel_fixture)
{
    upgrade();
    send(vectors::submit_share_server);
    const auto message = await(submitted);
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->share_id, 83u);
}

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__target_before_registration__protocol_violation, sl_channel_fixture)
{
    upgrade();
    send(vectors::set_target);
    BC_REQUIRE_EQUAL(await(stopped), error::protocol_violation);
}

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__registration_repeated__protocol_violation, sl_channel_fixture)
{
    upgrade();
    send(vectors::register_request);
    BC_REQUIRE_EQUAL(receive(), vectors::register_response);
    send(vectors::register_request);
    BC_REQUIRE_EQUAL(await(stopped), error::protocol_violation);
}

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__unknown_union_tag__unknown_message, sl_channel_fixture)
{
    upgrade();
    send(base16_chunk("0000000003000000" "0000000001000100" "0900000000000000" "0000000000000000"));
    BC_REQUIRE_EQUAL(await(stopped), error::unknown_message);
}

BC_FIXTURE_TEST_CASE(channel_sl__receive__malformed_message__invalid_message, sl_channel_fixture)
{
    upgrade();
    send(base16_chunk("00000000010000000300000000000000"));
    BC_REQUIRE_EQUAL(await(stopped), error::invalid_message);
}

BC_FIXTURE_TEST_CASE(channel_sl__receive__length_prefixed__invalid_heading, sl_channel_fixture)
{
    const auto size = system::possible_narrow_cast<uint32_t>(vectors::register_request.size());
    upgrade();
    send(system::splice(system::to_big_endian(size), vectors::register_request));
    BC_REQUIRE_EQUAL(await(stopped), error::invalid_heading);
}

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__request_without_upgrade__upgrade_required, sl_channel_fixture)
{
    send_text("GET / HTTP/1.1\r\nHost: example.com\r\n\r\n");
    BC_REQUIRE(receive_status() == http::status::upgrade_required);
    BC_REQUIRE_EQUAL(await(stopped), error::channel_dropped);
}

// tcp

BC_FIXTURE_TEST_CASE(channel_sl__tcp__register_request__subscriber_notified, sl_channel_fixture)
{
    send_tcp(vectors::register_request);
    const auto message = await(registered);
    BC_REQUIRE(message);
    BC_REQUIRE_EQUAL(message->user_agent, "Bitaxe Ultra");
}

BC_FIXTURE_TEST_CASE(channel_sl__tcp__register_response__stream, sl_channel_fixture)
{
    send_tcp(vectors::register_request);
    BC_REQUIRE_EQUAL(receive_tcp(vectors::register_response.size()), vectors::register_response);
}

BC_FIXTURE_TEST_CASE(channel_sl__tcp__streamed_messages__subscribers_notified, sl_channel_fixture)
{
    send_tcp(system::splice(vectors::register_request, vectors::submit_share_miner));
    const auto registration = await(registered);
    const auto share = await(submitted);
    BC_REQUIRE(registration);
    BC_REQUIRE(share);
    BC_REQUIRE_EQUAL(share->miner_graffiti, base16_chunk("6178653031"));
}

BC_FIXTURE_TEST_CASE(channel_sl__tcp__excess_segments__invalid_heading, sl_channel_fixture)
{
    send_tcp(base16_chunk("0002000000000000"));
    BC_REQUIRE_EQUAL(await(stopped), error::invalid_heading);
}

BC_FIXTURE_TEST_CASE(channel_sl__tcp__oversized_length__oversized_payload, sl_channel_fixture)
{
    send_tcp(base16_chunk("0000000000002000"));
    BC_REQUIRE_EQUAL(await(stopped), error::oversized_payload);
}

struct credentialed_sl_fixture
  : sl_channel_fixture
{
    credentialed_sl_fixture() NOEXCEPT
      : sl_channel_fixture(credentialed_sl)
    {
    }
};

BC_FIXTURE_TEST_CASE(channel_sl__tcp__credentialed__unauthorized, credentialed_sl_fixture)
{
    send_tcp(vectors::register_request);
    BC_REQUIRE_EQUAL(await(stopped), error::unauthorized);
}

BC_FIXTURE_TEST_CASE(channel_sl__dispatch__unauthorized_request_without_upgrade__unauthorized, credentialed_sl_fixture)
{
    send_text("GET / HTTP/1.1\r\nHost: example.com\r\n\r\n");
    BC_REQUIRE(receive_status() == http::status::unauthorized);
}

BC_AUTO_TEST_SUITE_END()
