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

#if !defined(HAVE_WINDOWS)
    #include <fcntl.h>
    #include <stdlib.h>
    #include <termios.h>
    #include <unistd.h>
#endif

BC_AUTO_TEST_SUITE(io_serial_tests)

using system::data_chunk;
using options = io::serial_options;

// A port that does not exist.
#if defined(HAVE_WINDOWS)
static const std::string missing{ "COM255" };
#else
static const std::string missing{ "/dev/libbitcoin-missing-serial" };
#endif

// options

BC_AUTO_TEST_CASE(io_serial_options__construct__default__115200_8n1)
{
    const options instance{};
    BC_REQUIRE_EQUAL(instance.baud_rate, 115'200u);
    BC_REQUIRE_EQUAL(instance.data_bits, 8u);
    BC_REQUIRE(instance.parity == options::parity_type::none);
    BC_REQUIRE(instance.stop_bits == options::stop_type::one);
    BC_REQUIRE(instance.flow_control == options::flow_type::none);
    BC_REQUIRE(instance.dtr);
    BC_REQUIRE(instance.rts);
    BC_REQUIRE(instance.is_valid());
}

BC_AUTO_TEST_CASE(io_serial_options__is_valid__zero_rate__false)
{
    const options instance{ .baud_rate = 0 };
    BC_REQUIRE(!instance.is_valid());
}

BC_AUTO_TEST_CASE(io_serial_options__is_valid__data_bits_bounds__expected)
{
    const options four{ .data_bits = 4 };
    const options five{ .data_bits = 5 };
    const options eight{ .data_bits = 8 };
    const options nine{ .data_bits = 9 };
    BC_REQUIRE(!four.is_valid());
    BC_REQUIRE(five.is_valid());
    BC_REQUIRE(eight.is_valid());
    BC_REQUIRE(!nine.is_valid());
}

BC_AUTO_TEST_CASE(io_serial_options__is_valid__nonstandard_rate__true)
{
    const options instance{ .baud_rate = 1'500'000 };
    BC_REQUIRE(instance.is_valid());
}

// to_device

#if defined(HAVE_WINDOWS)
BC_AUTO_TEST_CASE(io_serial__to_device__port_name__device_prefixed)
{
    BC_REQUIRE_EQUAL(io::serial::to_device("COM3"), "\\\\.\\COM3");
    BC_REQUIRE_EQUAL(io::serial::to_device("COM10"), "\\\\.\\COM10");
}

BC_AUTO_TEST_CASE(io_serial__to_device__device_path__unchanged)
{
    BC_REQUIRE_EQUAL(io::serial::to_device("\\\\.\\COM10"), "\\\\.\\COM10");
}
#else
BC_AUTO_TEST_CASE(io_serial__to_device__path__unchanged)
{
    BC_REQUIRE_EQUAL(io::serial::to_device("/dev/ttyACM1"), "/dev/ttyACM1");
    BC_REQUIRE_EQUAL(io::serial::to_device("/dev/cu.usbmodem1102"), "/dev/cu.usbmodem1102");
}
#endif

// closed

BC_AUTO_TEST_CASE(io_serial__construct__default__closed)
{
    io::context context{};
    const io::serial instance{ context };
    BC_REQUIRE(!instance.is_open());
    BC_REQUIRE(instance.get_executor() == context.get_executor());
}

BC_AUTO_TEST_CASE(io_serial__open__missing__file_system)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.open(missing, {}, ec);
    BC_REQUIRE_EQUAL(ec, error::file_system);
    BC_REQUIRE(!instance.is_open());
}

BC_AUTO_TEST_CASE(io_serial__open__invalid_options__invalid_configuration)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.open(missing, { .data_bits = 9 }, ec);
    BC_REQUIRE_EQUAL(ec, error::invalid_configuration);
    BC_REQUIRE(!instance.is_open());
}

BC_AUTO_TEST_CASE(io_serial__set_options__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.set_options({}, ec);
    BC_REQUIRE_EQUAL(ec, error::bad_stream);
}

BC_AUTO_TEST_CASE(io_serial__set_dtr__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.set_dtr(true, ec);
    BC_REQUIRE_EQUAL(ec, error::bad_stream);
}

BC_AUTO_TEST_CASE(io_serial__set_rts__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.set_rts(true, ec);
    BC_REQUIRE_EQUAL(ec, error::bad_stream);
}

BC_AUTO_TEST_CASE(io_serial__flush__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.flush(ec);
    BC_REQUIRE_EQUAL(ec, error::bad_stream);
}

BC_AUTO_TEST_CASE(io_serial__drain__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.drain(ec);
    BC_REQUIRE_EQUAL(ec, error::bad_stream);
}

BC_AUTO_TEST_CASE(io_serial__cancel__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    code ec{};
    instance.cancel(ec);
    BC_REQUIRE_EQUAL(ec, error::bad_stream);
}

BC_AUTO_TEST_CASE(io_serial__close__closed__success)
{
    io::context context{};
    io::serial instance{ context };
    code ec{ error::unknown };
    instance.close(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
}

BC_AUTO_TEST_CASE(io_serial__async_read_some__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    data_chunk data(1);
    code result{};
    instance.async_read_some(io::buffer(data.data(), data.size()), [&](const code& ec, size_t) NOEXCEPT { result = ec; });
    context.run();
    BC_REQUIRE_EQUAL(result, error::bad_stream);
}

BC_AUTO_TEST_CASE(io_serial__async_write_some__closed__bad_stream)
{
    io::context context{};
    io::serial instance{ context };
    const data_chunk data{ 0x42 };
    code result{};
    instance.async_write_some(io::buffer(data.data(), data.size()), [&](const code& ec, size_t) NOEXCEPT { result = ec; });
    context.run();
    BC_REQUIRE_EQUAL(result, error::bad_stream);
}

#if !defined(HAVE_WINDOWS)

// A pseudoterminal: the port opens the device, the test drives the master.
struct pty_fixture
{
    pty_fixture()
    {
        master = ::posix_openpt(O_RDWR | O_NOCTTY);
        BC_REQUIRE(master >= 0);
        BC_REQUIRE(is_zero(::grantpt(master)));
        BC_REQUIRE(is_zero(::unlockpt(master)));
        device = ::ptsname(master);
    }

    ~pty_fixture()
    {
        port.close();
        ::close(master);
    }

    // Write to the master (received by the port).
    void send(const std::string& text) const
    {
        BC_REQUIRE_EQUAL(::write(master, text.data(), text.size()),
            system::possible_narrow_sign_cast<ssize_t>(text.size()));
    }

    // Read from the master (sent by the port), blocking.
    std::string receive(size_t size) const
    {
        std::string out(size, '\0');
        const auto read = ::read(master, out.data(), out.size());
        BC_REQUIRE(read > 0);
        out.resize(system::possible_narrow_sign_cast<size_t>(read));
        return out;
    }

    // The terminal settings of the open port.
    termios settings() const
    {
        termios out{};
        BC_REQUIRE(is_zero(::tcgetattr(port.native_handle(), &out)));
        return out;
    }

    io::context context{};
    io::serial port{ context };
    std::string device{};
    int master{ -1 };
};

BC_FIXTURE_TEST_CASE(io_serial__open__pty__open_raw_8n1, pty_fixture)
{
    code ec{};
    port.open(device, {}, ec);
    const auto term = settings();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(port.is_open());
    BC_REQUIRE(is_zero(term.c_lflag & ICANON));
    BC_REQUIRE(is_zero(term.c_lflag & ECHO));
    BC_REQUIRE(is_zero(term.c_oflag & OPOST));
    BC_REQUIRE_EQUAL(term.c_cflag & CSIZE, static_cast<tcflag_t>(CS8));
    BC_REQUIRE(is_zero(term.c_cflag & PARENB));
    BC_REQUIRE(is_zero(term.c_cflag & CSTOPB));
    BC_REQUIRE_EQUAL(term.c_cc[VMIN], 1u);
}

BC_FIXTURE_TEST_CASE(io_serial__open__open__connect_failed, pty_fixture)
{
    code first{};
    code second{};
    port.open(device, {}, first);
    port.open(device, {}, second);
    BC_REQUIRE_EQUAL(first, error::success);
    BC_REQUIRE_EQUAL(second, error::connect_failed);
}

// The linux pseudoterminal forces eight data bits and no parity.
#if defined(HAVE_LINUX)
BC_FIXTURE_TEST_CASE(io_serial__open__odd_seven_two__stop_bits_mapped, pty_fixture)
{
    const options configured{ .data_bits = 7, .parity = options::parity_type::odd, .stop_bits = options::stop_type::two };
    code ec{};
    port.open(device, configured, ec);
    const auto term = settings();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(!is_zero(term.c_cflag & CSTOPB));
}

BC_FIXTURE_TEST_CASE(io_serial__open__even_five__open, pty_fixture)
{
    const options configured{ .data_bits = 5, .parity = options::parity_type::even };
    code ec{};
    port.open(device, configured, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(port.is_open());
}

BC_FIXTURE_TEST_CASE(io_serial__open__six_bits_hardware_flow__flow_mapped, pty_fixture)
{
    const options configured{ .data_bits = 6, .flow_control = options::flow_type::hardware };
    code ec{};
    port.open(device, configured, ec);
    const auto term = settings();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(!is_zero(term.c_cflag & CRTSCTS));
}
#else
BC_FIXTURE_TEST_CASE(io_serial__open__odd_seven_two__mapped, pty_fixture)
{
    const options configured{ .data_bits = 7, .parity = options::parity_type::odd, .stop_bits = options::stop_type::two };
    code ec{};
    port.open(device, configured, ec);
    const auto term = settings();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(term.c_cflag & CSIZE, static_cast<tcflag_t>(CS7));
    BC_REQUIRE(!is_zero(term.c_cflag & PARENB));
    BC_REQUIRE(!is_zero(term.c_cflag & PARODD));
    BC_REQUIRE(!is_zero(term.c_cflag & CSTOPB));
}

BC_FIXTURE_TEST_CASE(io_serial__open__even_five__mapped, pty_fixture)
{
    const options configured{ .data_bits = 5, .parity = options::parity_type::even };
    code ec{};
    port.open(device, configured, ec);
    const auto term = settings();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(term.c_cflag & CSIZE, static_cast<tcflag_t>(CS5));
    BC_REQUIRE(!is_zero(term.c_cflag & PARENB));
    BC_REQUIRE(is_zero(term.c_cflag & PARODD));
}

BC_FIXTURE_TEST_CASE(io_serial__open__six_bits_hardware_flow__mapped, pty_fixture)
{
    const options configured{ .data_bits = 6, .flow_control = options::flow_type::hardware };
    code ec{};
    port.open(device, configured, ec);
    const auto term = settings();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(term.c_cflag & CSIZE, static_cast<tcflag_t>(CS6));
    BC_REQUIRE(!is_zero(term.c_cflag & CRTSCTS));
}

#endif

BC_FIXTURE_TEST_CASE(io_serial__open__modem_lines_cleared__open, pty_fixture)
{
    code ec{};
    port.open(device, { .dtr = false, .rts = false }, ec);
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE(port.is_open());
}

BC_FIXTURE_TEST_CASE(io_serial__open__not_terminal__error, pty_fixture)
{
    code ec{};
    port.open("/dev/null", {}, ec);
    BC_REQUIRE(ec);
    BC_REQUIRE(!port.is_open());
}

BC_FIXTURE_TEST_CASE(io_serial__set_options__open__reconfigured, pty_fixture)
{
    code opened{};
    code set{};
    port.open(device, {}, opened);
    port.set_options({ .baud_rate = 230'400, .stop_bits = options::stop_type::two }, set);
    const auto term = settings();
    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(set, error::success);
    BC_REQUIRE(!is_zero(term.c_cflag & CSTOPB));
}

BC_FIXTURE_TEST_CASE(io_serial__set_options__invalid__invalid_configuration, pty_fixture)
{
    code ec{};
    port.open(device, {}, ec);
    port.set_options({ .baud_rate = 0 }, ec);
    BC_REQUIRE_EQUAL(ec, error::invalid_configuration);
}

#if defined(HAVE_LINUX)
BC_FIXTURE_TEST_CASE(io_serial__set_options__nonstandard_rate__success, pty_fixture)
{
    code opened{};
    code set{};
    port.open(device, {}, opened);
    port.set_options({ .baud_rate = 1'500'000 }, set);
    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(set, error::success);
}

BC_FIXTURE_TEST_CASE(io_serial__set_dtr__pty__bad_stream, pty_fixture)
{
    code opened{};
    code set{};
    port.open(device, {}, opened);
    port.set_dtr(false, set);
    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(set, error::bad_stream);
}

BC_FIXTURE_TEST_CASE(io_serial__set_rts__pty__bad_stream, pty_fixture)
{
    code opened{};
    code set{};
    port.open(device, {}, opened);
    port.set_rts(false, set);
    BC_REQUIRE_EQUAL(opened, error::success);
    BC_REQUIRE_EQUAL(set, error::bad_stream);
}
#endif

BC_FIXTURE_TEST_CASE(io_serial__flush__open__success, pty_fixture)
{
    code ec{};
    port.open(device, {}, ec);
    port.flush(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
}

BC_FIXTURE_TEST_CASE(io_serial__drain__open__success, pty_fixture)
{
    code ec{};
    port.open(device, {}, ec);
    port.drain(ec);
    BC_REQUIRE_EQUAL(ec, error::success);
}

BC_FIXTURE_TEST_CASE(io_serial__async_write_some__open__received_by_master, pty_fixture)
{
    const std::string sent{ "bitaxe" };
    code ec{};
    code result{ error::unknown };
    size_t written{};
    port.open(device, {}, ec);
    port.async_write_some(io::buffer(sent.data(), sent.size()), [&](const code& value, size_t size) NOEXCEPT { result = value; written = size; });
    context.run();
    const auto received = receive(sent.size());
    BC_REQUIRE_EQUAL(result, error::success);
    BC_REQUIRE_EQUAL(written, sent.size());
    BC_REQUIRE_EQUAL(received, sent);
}

BC_FIXTURE_TEST_CASE(io_serial__async_read_some__partial__bytes_available, pty_fixture)
{
    data_chunk buffer(64);
    code ec{};
    code result{ error::unknown };
    size_t read{};
    port.open(device, {}, ec);
    send("abc");
    port.async_read_some(io::buffer(buffer.data(), buffer.size()), [&](const code& value, size_t size) NOEXCEPT { result = value; read = size; });
    context.run();
    BC_REQUIRE_EQUAL(result, error::success);
    BC_REQUIRE_EQUAL(read, 3u);
    BC_REQUIRE_EQUAL(buffer.at(0), 'a');
    BC_REQUIRE_EQUAL(buffer.at(2), 'c');
}

BC_FIXTURE_TEST_CASE(io_serial__async_read_some__pending_then_sent__completes, pty_fixture)
{
    data_chunk buffer(64);
    code ec{};
    code result{ error::unknown };
    size_t read{};
    port.open(device, {}, ec);
    port.async_read_some(io::buffer(buffer.data(), buffer.size()), [&](const code& value, size_t size) NOEXCEPT { result = value; read = size; });
    io::post(context, [&]() NOEXCEPT { send("x"); });
    context.run();
    BC_REQUIRE_EQUAL(result, error::success);
    BC_REQUIRE_EQUAL(read, 1u);
}

BC_FIXTURE_TEST_CASE(io_serial__async_read_some__cancel__operation_canceled, pty_fixture)
{
    data_chunk buffer(64);
    code ec{};
    code result{ error::unknown };
    port.open(device, {}, ec);
    port.async_read_some(io::buffer(buffer.data(), buffer.size()), [&](const code& value, size_t) NOEXCEPT { result = value; });
    port.cancel(ec);
    context.run();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(result, error::operation_canceled);
    BC_REQUIRE(port.is_open());
}

BC_FIXTURE_TEST_CASE(io_serial__async_read_some__close__operation_canceled, pty_fixture)
{
    data_chunk buffer(64);
    code ec{};
    code result{ error::unknown };
    port.open(device, {}, ec);
    port.async_read_some(io::buffer(buffer.data(), buffer.size()), [&](const code& value, size_t) NOEXCEPT { result = value; });
    port.close(ec);
    context.run();
    BC_REQUIRE_EQUAL(ec, error::success);
    BC_REQUIRE_EQUAL(result, error::operation_canceled);
    BC_REQUIRE(!port.is_open());
}

BC_FIXTURE_TEST_CASE(io_serial__move_construct__open__moved, pty_fixture)
{
    code ec{};
    port.open(device, {}, ec);
    const auto handle = port.native_handle();
    const io::serial moved{ std::move(port) };
    BC_REQUIRE(moved.is_open());
    BC_REQUIRE_EQUAL(moved.native_handle(), handle);
    BC_REQUIRE(!port.is_open());
}

BC_FIXTURE_TEST_CASE(io_serial__move_assign__open__moved, pty_fixture)
{
    io::serial other{ context };
    code ec{};
    port.open(device, {}, ec);
    const auto handle = port.native_handle();
    other = std::move(port);
    BC_REQUIRE(other.is_open());
    BC_REQUIRE_EQUAL(other.native_handle(), handle);
    BC_REQUIRE(!port.is_open());
}

#endif

BC_AUTO_TEST_SUITE_END()
