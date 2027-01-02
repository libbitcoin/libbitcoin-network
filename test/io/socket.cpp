/**
 * Copyright (c) 2011-2027 libbitcoin developers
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

#if defined(HAVE_WINDOWS)
    #include <winsock2.h>
    #if defined(HAVE_WINDOWS_LIBS)
        #pragma comment(lib, "ws2_32.lib")
    #endif
#else
    #include <cstddef>
    #include <filesystem>
    #include <fstream>
    #include <sys/socket.h>
    #include <sys/un.h>
    #include <unistd.h>
#endif

BC_AUTO_TEST_SUITE(io_socket_tests)

namespace ip = system::ip;
using system::data_chunk;

static const io::endpoint loopback{ ip::address{ ip::ipv4{ { 127, 0, 0, 1 } } }, 0 };

// A loopback acceptor on an ephemeral port.
struct loopback_fixture
{
    loopback_fixture()
      : acceptor(context, loopback), client(context), server(context)
    {
        BC_REQUIRE(acceptor.is_open());
        port = acceptor.local_endpoint().port();
        BC_REQUIRE(is_nonzero(port));
    }

    io::endpoint target() const
    {
        return { loopback.address(), port };
    }

    // Connect the client (async) and accept the server (async).
    void connect()
    {
        code accepted{ error::unknown };
        code connected{ error::unknown };
        acceptor.async_accept(server, [&](const code& ec) NOEXCEPT
        {
            accepted = ec;
        });

        client.async_connect(target(), [&](const code& ec) NOEXCEPT
        {
            connected = ec;
        });

        context.run();
        context.restart();
        BC_REQUIRE_EQUAL(accepted, error::success);
        BC_REQUIRE_EQUAL(connected, error::success);
    }

    io::context context{};
    io::acceptor acceptor;
    io::socket client;
    io::socket server;
    uint16_t port{};
};

// Posts itself to context until stopped.
struct reposter
{
    void operator()() NOEXCEPT
    {
        if (!stopped)
            io::post(context, [this]() NOEXCEPT { (*this)(); });
    }

    io::context& context;
    bool stopped{};
};

// acceptor

BC_AUTO_TEST_CASE(io_acceptor__construct__unbindable__closed)
{
    io::context context{};
    const io::acceptor first{ context, loopback };
    BC_REQUIRE(first.is_open());
    const io::endpoint taken{ loopback.address(), first.local_endpoint().port() };

    io::acceptor second{ context };
    code ec{};
    second.open(io::tcp::v4(), ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    second.bind(taken, ec);
    BC_REQUIRE(ec);
}

BC_FIXTURE_TEST_CASE(io_acceptor__async_accept__cancel__operation_canceled, loopback_fixture)
{
    code accepted{};
    acceptor.async_accept(server, [&](const code& ec) NOEXCEPT { accepted = ec; });
    code ec{};
    acceptor.cancel(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    context.run();
    BC_REQUIRE_EQUAL(accepted, error::operation_canceled);
    BC_REQUIRE(!server.is_open());
}

BC_FIXTURE_TEST_CASE(io_acceptor__async_accept__close__operation_canceled, loopback_fixture)
{
    code accepted{};
    acceptor.async_accept(server, [&](const code& ec) NOEXCEPT { accepted = ec; });
    code ec{};
    acceptor.close(ec);
    context.run();
    BC_REQUIRE_EQUAL(accepted, error::operation_canceled);
    BC_REQUIRE(!acceptor.is_open());
}

BC_FIXTURE_TEST_CASE(io_acceptor__async_accept__open_peer__connect_failed, loopback_fixture)
{
    code ec{};
    server.open(io::tcp::v4(), ec);
    code accepted{};
    acceptor.async_accept(server, [&](const code& ec) NOEXCEPT { accepted = ec; });
    context.run();
    BC_REQUIRE_EQUAL(accepted, error::connect_failed);
}

BC_FIXTURE_TEST_CASE(io_acceptor__async_accept__handler_reposting__accepted, loopback_fixture)
{
    reposter work{ context };
    code accepted{ error::unknown };
    acceptor.async_accept(server, [&](const code& ec) NOEXCEPT
    {
        accepted = ec;
        work.stopped = true;
    });

    client.async_connect(target(), [&](const code&) NOEXCEPT {});
    work();
    context.run();
    BC_REQUIRE_EQUAL(accepted, error::success);
}

// connect

BC_FIXTURE_TEST_CASE(io_socket__async_connect__accepted__endpoints_match, loopback_fixture)
{
    connect();
    BC_REQUIRE(client.is_open());
    BC_REQUIRE(server.is_open());
    BC_REQUIRE_EQUAL(client.remote_endpoint().port(), port);
    BC_REQUIRE(server.remote_endpoint() == client.local_endpoint());
}

BC_FIXTURE_TEST_CASE(io_socket__async_connect__refused__connection_refused, loopback_fixture)
{
    code connected{};
    client.async_connect(test::refuser(), [&](const code& ec) NOEXCEPT { connected = ec; });
    context.run();
    BC_REQUIRE_EQUAL(connected, error::connection_refused);
}

BC_FIXTURE_TEST_CASE(io_socket__connect__sync__accepted, loopback_fixture)
{
    code ec{};
    client.connect(target(), ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    acceptor.accept(server, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(server.remote_endpoint() == client.local_endpoint());
}

BC_FIXTURE_TEST_CASE(io_async_connect__range__first_refused_second_accepted, loopback_fixture)
{
    io::acceptor closed{ context, loopback };
    const io::endpoint refused{ loopback.address(), closed.local_endpoint().port() };
    code ec{};
    closed.close(ec);

    code accepted{ error::unknown };
    code connected{ error::unknown };
    io::endpoint connected_to{};
    acceptor.async_accept(server, [&](const code& ec) NOEXCEPT { accepted = ec; });
    io::async_connect(client, { refused, target() }, [&](const code& ec, const io::endpoint& point) NOEXCEPT
    {
        connected = ec;
        connected_to = point;
    });

    context.run();
    BC_REQUIRE_EQUAL(connected, error::success);
    BC_REQUIRE_EQUAL(accepted, error::success);
    BC_REQUIRE(connected_to == target());
}

BC_FIXTURE_TEST_CASE(io_async_connect__empty_range__resolve_failed, loopback_fixture)
{
    code connected{};
    io::async_connect(client, {}, [&](const code& ec, const io::endpoint&) NOEXCEPT { connected = ec; });
    context.run();
    BC_REQUIRE_EQUAL(connected, error::resolve_failed);
}

// read/write

BC_FIXTURE_TEST_CASE(io_socket__async_write_read__exchanged, loopback_fixture)
{
    connect();
    const std::string sent{ "hello world" };
    std::string received(sent.size(), '\0');
    code wrote{ error::unknown };
    code read{ error::unknown };
    size_t read_size{};
    io::async_write(client, io::buffer(sent), [&](const code& ec, size_t) NOEXCEPT { wrote = ec; });
    io::async_read(server, io::buffer(received), [&](const code& ec, size_t size) NOEXCEPT
    {
        read = ec;
        read_size = size;
    });

    context.run();
    BC_REQUIRE_EQUAL(wrote, error::success);
    BC_REQUIRE_EQUAL(read, error::success);
    BC_REQUIRE_EQUAL(read_size, sent.size());
    BC_REQUIRE_EQUAL(received, sent);
}

BC_FIXTURE_TEST_CASE(io_socket__async_write__gathered_large__received_whole, loopback_fixture)
{
    connect();
    data_chunk head(100'000);
    data_chunk tail(150'000);
    std::iota(head.begin(), head.end(), uint8_t{ 1 });
    std::iota(tail.begin(), tail.end(), uint8_t{ 7 });
    const std::array<io::const_buffer, 2> buffers{ io::buffer(std::as_const(head)), io::buffer(std::as_const(tail)) };
    data_chunk received(head.size() + tail.size());
    size_t written{};
    size_t read{};
    io::async_write(client, buffers, [&](const code&, size_t size) NOEXCEPT { written = size; });
    io::async_read(server, io::buffer(received), [&](const code&, size_t size) NOEXCEPT { read = size; });
    context.run();

    data_chunk expected{ head };
    expected.insert(expected.end(), tail.begin(), tail.end());
    BC_REQUIRE_EQUAL(written, expected.size());
    BC_REQUIRE_EQUAL(read, expected.size());
    BC_REQUIRE(received == expected);
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__peer_closed__peer_disconnect, loopback_fixture)
{
    connect();
    code ec{};
    client.close(ec);
    data_chunk buffer(10);
    code read{};
    server.async_read_some(io::buffer(buffer), [&](const code& ec, size_t) NOEXCEPT { read = ec; });
    context.run();
    BC_REQUIRE_EQUAL(read, error::peer_disconnect);
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__peer_shutdown_send__peer_disconnect, loopback_fixture)
{
    connect();
    code ec{};
    client.shutdown(io::socket::shutdown_type::send, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    data_chunk buffer(10);
    code read{};
    server.async_read_some(io::buffer(buffer), [&](const code& ec, size_t) NOEXCEPT { read = ec; });
    context.run();
    BC_REQUIRE_EQUAL(read, error::peer_disconnect);
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__cancel__operation_canceled, loopback_fixture)
{
    connect();
    data_chunk buffer(10);
    code read{};
    server.async_read_some(io::buffer(buffer), [&](const code& ec, size_t) NOEXCEPT { read = ec; });
    code ec{};
    server.cancel(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    context.run();
    BC_REQUIRE_EQUAL(read, error::operation_canceled);
    BC_REQUIRE(server.is_open());
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__close__operation_canceled, loopback_fixture)
{
    connect();
    data_chunk buffer(10);
    code read{};
    server.async_read_some(io::buffer(buffer), [&](const code& ec, size_t) NOEXCEPT { read = ec; });
    code ec{};
    server.close(ec);
    context.run();
    BC_REQUIRE_EQUAL(read, error::operation_canceled);
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__empty_buffer__success_zero, loopback_fixture)
{
    connect();
    code read{ error::unknown };
    size_t read_size{ 42 };
    server.async_read_some(io::mutable_buffer{}, [&](const code& ec, size_t size) NOEXCEPT
    {
        read = ec;
        read_size = size;
    });

    context.run();
    BC_REQUIRE_EQUAL(read, error::success);
    BC_REQUIRE_EQUAL(read_size, 0u);
}

BC_AUTO_TEST_CASE(io_socket__async_read_some__completion_unrun_at_shutdown__handler_released)
{
    std::weak_ptr<bool> released{};
    {
        loopback_fixture fixture{};
        fixture.connect();
        const auto captured = std::make_shared<bool>();
        released = captured;
        fixture.server.async_read_some(io::mutable_buffer{}, [captured](const code&, size_t) NOEXCEPT {});
    }

    BC_REQUIRE(released.expired());
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__closed_socket__bad_stream, loopback_fixture)
{
    data_chunk buffer(10);
    code read{};
    client.async_read_some(io::buffer(buffer), [&](const code& ec, size_t) NOEXCEPT { read = ec; });
    context.run();
    BC_REQUIRE_EQUAL(read, error::bad_stream);
}

BC_FIXTURE_TEST_CASE(io_socket__write_read__sync__exchanged, loopback_fixture)
{
    connect();
    const std::string sent{ "line one\r\nline two" };
    code ec{};
    BC_REQUIRE_EQUAL(io::write(client, io::buffer(sent), ec), sent.size());
    BC_REQUIRE_EQUAL(ec, error::success);

    std::string text{};
    const auto size = io::read_until(server, text, "\r\n", ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(text.substr(0, size), "line one\r\n");
}

BC_FIXTURE_TEST_CASE(io_socket__read_some__non_blocking_no_data__would_block, loopback_fixture)
{
    connect();
    code ec{};
    server.non_blocking(true, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(server.non_blocking());
    data_chunk buffer(10);
    BC_REQUIRE_EQUAL(server.read_some(io::buffer(buffer), ec), 0u);
    BC_REQUIRE_EQUAL(ec, error::would_block);
}

BC_FIXTURE_TEST_CASE(io_socket__move__open_state_moved, loopback_fixture)
{
    connect();
    io::socket moved{ std::move(server) };
    BC_REQUIRE(moved.is_open());
    BC_REQUIRE(!server.is_open());

    const std::string sent{ "after move" };
    std::string received(sent.size(), '\0');
    io::async_write(client, io::buffer(sent), [](const code&, size_t) NOEXCEPT {});
    io::async_read(moved, io::buffer(received), [](const code&, size_t) NOEXCEPT {});
    context.run();
    BC_REQUIRE_EQUAL(received, sent);
}

BC_FIXTURE_TEST_CASE(io_socket__strand__completes_in_strand, loopback_fixture)
{
    connect();
    const io::strand strand{ context };
    io::socket stranded{ strand };
    code ec{};
    stranded.connect(target(), ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    io::socket peer{ context };
    acceptor.accept(peer, ec);
    BC_REQUIRE_EQUAL(ec, error::success);

    auto in_strand = false;
    const std::string sent{ "x" };
    std::string received(1, '\0');
    io::write(peer, io::buffer(sent), ec);
    stranded.async_read_some(io::buffer(received), [&](const code&, size_t) NOEXCEPT { in_strand = strand.running_in_this_thread(); });
    context.run();
    BC_REQUIRE(in_strand);
    BC_REQUIRE_EQUAL(received, sent);
}

// half_closed

struct connected_pair
{
    connected_pair() NOEXCEPT
      : acceptor(service), accepted(service), connected(service)
    {
        code ec{};
        acceptor.open(io::tcp::v4(), ec);
        acceptor.bind(test::loopback(), ec);
        acceptor.listen(ec);
        connected.connect(acceptor.local_endpoint(ec), ec);
        acceptor.accept(accepted, ec);
        ok = !ec;
    }

    io::context service{};
    io::acceptor acceptor;
    io::socket accepted;
    io::socket connected;
    bool ok{};
};

// The FIN is delivered by the stack, not the caller.
static bool half_closed_within(io::socket& sock, size_t milliseconds) NOEXCEPT
{
    for (size_t time{}; time < milliseconds; time += 10)
    {
        if (sock.half_closed())
            return true;

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return sock.half_closed();
}

BC_AUTO_TEST_CASE(io_socket__half_closed__unopened__false)
{
    io::context service{};
    io::socket sock(service);
    BC_REQUIRE(!sock.half_closed());
}

BC_AUTO_TEST_CASE(io_socket__half_closed__connected__false)
{
    connected_pair connection{};
    BC_REQUIRE(connection.ok);
    BC_REQUIRE(!connection.accepted.half_closed());
    BC_REQUIRE(!connection.connected.half_closed());
}

BC_AUTO_TEST_CASE(io_socket__half_closed__peer_shutdown__true)
{
    connected_pair connection{};
    BC_REQUIRE(connection.ok);

    code ec{};
    connection.connected.shutdown(io::socket::shutdown_type::send, ec);
    BC_REQUIRE(!ec);

    BC_REQUIRE(half_closed_within(connection.accepted, 1000));
}

BC_AUTO_TEST_CASE(io_socket__half_closed__peer_close__true)
{
    connected_pair connection{};
    BC_REQUIRE(connection.ok);

    code ec{};
    connection.connected.close(ec);
    BC_REQUIRE(!ec);

    BC_REQUIRE(half_closed_within(connection.accepted, 1000));
}

BC_AUTO_TEST_CASE(io_socket__half_closed__peer_shutdown_with_unread_data__true)
{
    connected_pair connection{};
    BC_REQUIRE(connection.ok);

    code ec{};
    const std::string text{ "unconsumed" };
    connection.connected.write_some(io::buffer(text), ec);
    BC_REQUIRE(!ec);

    connection.connected.shutdown(io::socket::shutdown_type::send, ec);
    BC_REQUIRE(!ec);

    BC_REQUIRE(half_closed_within(connection.accepted, 1000));
    BC_REQUIRE(is_nonzero(connection.accepted.available(ec)));
    BC_REQUIRE(!ec);
}

BC_AUTO_TEST_CASE(io_socket__half_closed__peer_reset__true)
{
    connected_pair connection{};
    BC_REQUIRE(connection.ok);

    const struct linger reset{ 1, 0 };
    BC_REQUIRE(is_zero(::setsockopt(connection.connected.native_handle(), SOL_SOCKET, SO_LINGER, system::pointer_cast<const char>(&reset), sizeof(reset))));

    code ec{};
    connection.connected.close(ec);
    BC_REQUIRE(!ec);

    BC_REQUIRE(half_closed_within(connection.accepted, 1000));
}

BC_AUTO_TEST_CASE(io_socket__half_closed__opened_unconnected__false)
{
    io::context service{};
    io::socket sock(service);
    code ec{};
    sock.open(io::tcp::v4(), ec);
    BC_REQUIRE(!ec);
    BC_REQUIRE(!sock.half_closed());
}

// udp

// A loopback udp receiver on an ephemeral port.
struct udp_fixture
{
    udp_fixture()
      : sender(context), receiver(context)
    {
        code ec{};
        receiver.open(io::udp::v4(), ec);
        BC_REQUIRE(!ec);
        receiver.bind(loopback, ec);
        BC_REQUIRE(!ec);
        target = receiver.local_endpoint();
        BC_REQUIRE(is_nonzero(target.port()));
    }

    // Open and connect the sender (sync).
    void connect()
    {
        code ec{};
        sender.open(io::udp::v4(), ec);
        BC_REQUIRE(!ec);
        sender.connect(target, ec);
        BC_REQUIRE(!ec);
    }

    // Send a datagram of no bytes (io writes of no bytes send nothing).
    void send_empty()
    {
#if defined(HAVE_WINDOWS)
        const auto handle = static_cast<SOCKET>(sender.native_handle());
#else
        const auto handle = sender.native_handle();
#endif
        BC_REQUIRE_EQUAL(::send(handle, "", 0, 0), 0);
    }

    io::context context{};
    io::socket sender;
    io::socket receiver;
    io::endpoint target{};
};

BC_AUTO_TEST_CASE(io_udp__of__address_family__expected)
{
    const io::endpoint v6{ ip::address{ ip::ipv6{} }, 42 };
    BC_REQUIRE(!io::udp::of(loopback).is_v6());
    BC_REQUIRE(io::udp::of(v6).is_v6());
    BC_REQUIRE(io::udp::of(v6) == io::udp::v6());
    BC_REQUIRE(io::udp::of(loopback) == io::udp::v4());
}

BC_FIXTURE_TEST_CASE(io_socket__async_connect__udp__connected_to_target, udp_fixture)
{
    code opened{ error::unknown };
    code connected{ error::unknown };
    sender.open(io::udp::v4(), opened);
    sender.async_connect(target, [&](const code& ec) NOEXCEPT { connected = ec; });
    context.run();
    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(connected, error::success);
    BC_REQUIRE(sender.remote_endpoint() == target);
}

BC_FIXTURE_TEST_CASE(io_socket__open__udp_open__connect_failed, udp_fixture)
{
    code ec{};
    receiver.open(io::udp::v4(), ec);
    BC_REQUIRE_EQUAL(ec, error::connect_failed);
}

BC_FIXTURE_TEST_CASE(io_socket__write_some__udp__one_datagram_per_read, udp_fixture)
{
    connect();
    code ec{};
    const std::string first{ "abc" };
    const std::string second{ "defg" };
    std::string received1(10, '\0');
    std::string received2(10, '\0');
    const auto wrote1 = sender.write_some(io::buffer(first), ec);
    const auto wrote2 = sender.write_some(io::buffer(second), ec);
    const auto read1 = receiver.read_some(io::buffer(received1), ec);
    const auto read2 = receiver.read_some(io::buffer(received2), ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(wrote1, first.size());
    BC_REQUIRE_EQUAL(wrote2, second.size());
    BC_REQUIRE_EQUAL(received1.substr(0, read1), first);
    BC_REQUIRE_EQUAL(received2.substr(0, read2), second);
}

BC_FIXTURE_TEST_CASE(io_socket__async_write_read__udp__datagram_received, udp_fixture)
{
    connect();
    const std::string sent{ "bs.test:1|c" };
    std::string received(64, '\0');
    code wrote{ error::unknown };
    code read{ error::unknown };
    size_t read_size{};
    io::async_write(sender, io::buffer(sent), [&](const code& ec, size_t) NOEXCEPT { wrote = ec; });
    receiver.async_read_some(io::buffer(received), [&](const code& ec, size_t size) NOEXCEPT
    {
        read = ec;
        read_size = size;
    });

    context.run();
    BC_REQUIRE_EQUAL(wrote, error::success);
    BC_REQUIRE_EQUAL(read, error::success);
    BC_REQUIRE_EQUAL(received.substr(0, read_size), sent);
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__udp_empty_datagram__success_zero, udp_fixture)
{
    connect();
    send_empty();
    data_chunk buffer(10);
    code read{ error::unknown };
    size_t read_size{ 42 };
    receiver.async_read_some(io::buffer(buffer), [&](const code& ec, size_t size) NOEXCEPT
    {
        read = ec;
        read_size = size;
    });

    context.run();
    BC_REQUIRE_EQUAL(read, error::success);
    BC_REQUIRE_EQUAL(read_size, 0u);
}

BC_FIXTURE_TEST_CASE(io_socket__async_read_some__udp_close__operation_canceled, udp_fixture)
{
    data_chunk buffer(10);
    code read{};
    receiver.async_read_some(io::buffer(buffer), [&](const code& ec, size_t) NOEXCEPT { read = ec; });
    receiver.close();
    context.run();
    BC_REQUIRE_EQUAL(read, error::operation_canceled);
}

// resolver

BC_AUTO_TEST_CASE(io_resolver__async_resolve__numeric__endpoint)
{
    io::context context{};
    io::resolver resolver{ context };
    code resolved{ error::unknown };
    io::endpoints range{};
    resolver.async_resolve("127.0.0.1", "8333", [&](const code& ec, const io::endpoints& result) NOEXCEPT
    {
        resolved = ec;
        range = result;
    });

    context.run();
    BC_REQUIRE_EQUAL(resolved, error::success);
    BC_REQUIRE_EQUAL(range.size(), 1u);
    BC_REQUIRE(range.front() == io::endpoint(ip::address{ ip::ipv4{ { 127, 0, 0, 1 } } }, 8333));
}

BC_AUTO_TEST_CASE(io_resolver__cancel__operation_canceled)
{
    io::context context{};
    io::resolver resolver{ context };
    code resolved{};
    resolver.async_resolve("127.0.0.1", "8333", [&](const code& ec, const io::endpoints&) NOEXCEPT { resolved = ec; });
    resolver.cancel();
    context.run();
    BC_REQUIRE_EQUAL(resolved, error::operation_canceled);
}

#if !defined(HAVE_WINDOWS)

// unix acceptor

static std::string unique_unix_path(const char* tag)
{
    const auto name = "bc-net-" + std::string(tag) + "-" +
        std::to_string(::getpid()) + ".sock";
    auto candidate = (std::filesystem::temp_directory_path() / name).string();
    if (candidate.size() >= sizeof(sockaddr_un::sun_path))
        candidate = (std::filesystem::path("/tmp") / name).string();
    return candidate;
}

static int connect_unix(const std::string& path)
{
    const auto fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    socklen_t len{};

    if (!path.empty() && path.front() == '@')
    {
        const auto name = path.substr(1);
        if (name.empty() || name.size() > sizeof(addr.sun_path) - 1)
        {
            ::close(fd);
            return -1;
        }
        addr.sun_path[0] = '\0';
        std::copy(name.begin(), name.end(), addr.sun_path + 1);
        len = static_cast<socklen_t>(
            offsetof(sockaddr_un, sun_path) + 1 + name.size());
    }
    else
    {
        if (path.empty() || path.size() >= sizeof(addr.sun_path))
        {
            ::close(fd);
            return -1;
        }
        std::copy(path.begin(), path.end(), addr.sun_path);
        addr.sun_path[path.size()] = '\0';
        len = static_cast<socklen_t>(
            offsetof(sockaddr_un, sun_path) + path.size() + 1);
    }

    if (::connect(fd, reinterpret_cast<const sockaddr*>(&addr), len) != 0)
    {
        ::close(fd);
        return -1;
    }

    return fd;
}

BC_AUTO_TEST_CASE(io_acceptor__bind_unix__closed__bad_stream)
{
    const auto path = unique_unix_path("closed");
    {
        std::ofstream file{ path };
        file << "keep";
    }

    io::context context{};
    io::acceptor acceptor{ context };
    code ec{};
    acceptor.bind_unix(path, ec);
    BC_REQUIRE_EQUAL(ec, error::bad_stream);
    BC_REQUIRE(std::filesystem::exists(path));
    std::filesystem::remove(path);
}

BC_AUTO_TEST_CASE(io_acceptor__bind_unix__empty__invalid_argument)
{
    io::context context{};
    io::acceptor acceptor{ context };
    code ec{};
    acceptor.open_unix(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    acceptor.bind_unix("", ec);
    BC_REQUIRE_EQUAL(ec, system::error::invalid_argument);
}

BC_AUTO_TEST_CASE(io_acceptor__bind_unix__regular_file__preserved)
{
    const auto path = unique_unix_path("regular");
    {
        std::ofstream file{ path };
        file << "keep";
    }

    io::context context{};
    io::acceptor acceptor{ context };
    code ec{};
    acceptor.open_unix(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    acceptor.bind_unix(path, ec);
    BC_REQUIRE_EQUAL(ec, error::address_in_use);
    BC_REQUIRE(std::filesystem::exists(path));
    std::filesystem::remove(path);
}

BC_AUTO_TEST_CASE(io_acceptor__bind_unix__active_listener__address_in_use)
{
    const auto path = unique_unix_path("active");
    std::filesystem::remove(path);

    io::context context{};
    io::acceptor first{ context };
    code ec{};
    first.open_unix(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    first.bind_unix(path, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    first.listen(ec);
    BC_REQUIRE_EQUAL(ec, error::success);

    io::acceptor second{ context };
    second.open_unix(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    second.bind_unix(path, ec);
    BC_REQUIRE_EQUAL(ec, error::address_in_use);
    BC_REQUIRE(std::filesystem::exists(path));

    first.close(ec);
    BC_REQUIRE(!std::filesystem::exists(path));
}

BC_AUTO_TEST_CASE(io_acceptor__bind_unix__stale_socket__accepts_and_unlinks)
{
    const auto path = unique_unix_path("stale");
    std::filesystem::remove(path);

    // Create a stale socket file left behind on disk.
    const auto stale = ::socket(AF_UNIX, SOCK_STREAM, 0);
    BC_REQUIRE(stale >= 0);
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    BC_REQUIRE(path.size() < sizeof(addr.sun_path));
    std::copy(path.begin(), path.end(), addr.sun_path);
    const auto len = static_cast<socklen_t>(
        offsetof(sockaddr_un, sun_path) + path.size() + 1);
    BC_REQUIRE_EQUAL(::bind(stale, reinterpret_cast<const sockaddr*>(&addr), len), 0);
    ::close(stale);
    BC_REQUIRE(std::filesystem::exists(path));

    io::context context{};
    io::acceptor acceptor{ context };
    code ec{};
    acceptor.open_unix(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    acceptor.bind_unix(path, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    acceptor.listen(ec);
    BC_REQUIRE_EQUAL(ec, error::success);

    const auto client = connect_unix(path);
    BC_REQUIRE(client >= 0);

    io::socket server{ context };
    acceptor.accept(server, ec);
    BC_REQUIRE_EQUAL(ec, error::success);

    const std::string sent{ "ping" };
    BC_REQUIRE_EQUAL(::send(client, sent.data(), sent.size(), 0),
        static_cast<ssize_t>(sent.size()));

    std::string received(sent.size(), '\0');
    io::read(server, io::buffer(received), ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(received, sent);

    ::close(client);
    acceptor.close(ec);
    BC_REQUIRE(!std::filesystem::exists(path));
}

#if defined(__linux__)
BC_AUTO_TEST_CASE(io_acceptor__bind_unix__abstract__accepts)
{
    const auto path = "@bc-net-abstract-" + std::to_string(::getpid());

    io::context context{};
    io::acceptor acceptor{ context };
    code ec{};
    acceptor.open_unix(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    acceptor.bind_unix(path, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    acceptor.listen(ec);
    BC_REQUIRE_EQUAL(ec, error::success);

    const auto client = connect_unix(path);
    BC_REQUIRE(client >= 0);

    io::socket server{ context };
    acceptor.accept(server, ec);
    BC_REQUIRE_EQUAL(ec, error::success);

    const std::string sent{ "pong" };
    BC_REQUIRE_EQUAL(::send(client, sent.data(), sent.size(), 0),
        static_cast<ssize_t>(sent.size()));

    std::string received(sent.size(), '\0');
    io::read(server, io::buffer(received), ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(received, sent);

    ::close(client);
    acceptor.close(ec);
}
#endif

#endif

BC_AUTO_TEST_SUITE_END()
