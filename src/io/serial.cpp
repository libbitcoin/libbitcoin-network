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
#include <bitcoin/network/io/serial.hpp>

#include <bitcoin/network/define.hpp>
#include "backend.hpp"
#include "native.hpp"

#if !defined(HAVE_WINDOWS)
    #include <termios.h>
#endif
#if defined(HAVE_APPLE)
    #include <IOKit/serial/ioss.h>
#endif

namespace libbitcoin {
namespace network {
namespace io {

using namespace system;
using namespace detail;

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
BC_PUSH_WARNING(NO_REINTERPRET_CAST)

using parity_type = serial_options::parity_type;
using stop_type = serial_options::stop_type;
using flow_type = serial_options::flow_type;

static descriptor_ptr make_descriptor(const executor& executor) NOEXCEPT
{
    return std::make_shared<descriptor>(executor.context().scheduler());
}

static detail::backend& backend_of(const executor& executor) NOEXCEPT
{
    return executor.context().scheduler().backend();
}

// Deliver the result on the executor (never within the initiating call).
static void post_result(const executor& executor,
    const serial::io_handler& handler, const code& ec) NOEXCEPT
{
    executor.post([handler, ec]() NOEXCEPT
    {
        handler(ec, zero);
    });
}

template <typename Buffers>
static size_t total_size(const Buffers& buffers) NOEXCEPT
{
    size_t total{};
    for (const auto& buffer: buffers)
        total = ceilinged_add(total, buffer.size());

    return total;
}

// Platform.
// ----------------------------------------------------------------------------

#if defined(HAVE_WINDOWS)

static int file_error() NOEXCEPT
{
    return sign_cast<int>(::GetLastError());
}

static HANDLE to_handle(native_socket handle) NOEXCEPT
{
    return reinterpret_cast<HANDLE>(handle);
}

template <typename Buffers>
static std::vector<WSABUF> to_native(const Buffers& buffers) NOEXCEPT
{
    std::vector<WSABUF> out{};
    out.reserve(buffers.size());
    for (const auto& buffer: buffers)
        out.push_back(
        {
            possible_narrow_cast<ULONG>(buffer.size()),
            pointer_cast<CHAR>(const_cast<void*>(buffer.data()))
        });

    return out;
}

static native_socket open_device(const std::string& device,
    int& native) NOEXCEPT
{
    const auto handle = ::CreateFileW(to_utf16(device).c_str(),
        GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
        FILE_FLAG_OVERLAPPED, nullptr);

    native = handle == INVALID_HANDLE_VALUE ? file_error() : 0;
    return reinterpret_cast<native_socket>(handle);
}

// A read completes as soon as any byte is received.
static bool configure(native_socket socket, const serial_options& options,
    int& native) NOEXCEPT
{
    const auto handle = to_handle(socket);
    DCB state{};
    state.DCBlength = sizeof(state);
    if (is_zero(::GetCommState(handle, &state)))
    {
        native = file_error();
        return false;
    }

    const auto hardware = options.flow_control == flow_type::hardware;
    state.BaudRate = options.baud_rate;
    state.ByteSize = options.data_bits;
    state.Parity = options.parity == parity_type::odd ? ODDPARITY :
        (options.parity == parity_type::even ? EVENPARITY : NOPARITY);
    state.StopBits = options.stop_bits == stop_type::two ? TWOSTOPBITS :
        ONESTOPBIT;
    state.fBinary = TRUE;
    state.fParity = options.parity == parity_type::none ? FALSE : TRUE;
    state.fOutxCtsFlow = hardware ? TRUE : FALSE;
    state.fOutxDsrFlow = FALSE;
    state.fDsrSensitivity = FALSE;
    state.fOutX = FALSE;
    state.fInX = FALSE;
    state.fNull = FALSE;
    state.fErrorChar = FALSE;
    state.fAbortOnError = FALSE;
    state.fDtrControl = options.dtr ? DTR_CONTROL_ENABLE : DTR_CONTROL_DISABLE;
    state.fRtsControl = hardware ? RTS_CONTROL_HANDSHAKE :
        (options.rts ? RTS_CONTROL_ENABLE : RTS_CONTROL_DISABLE);

    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier = MAXDWORD;
    timeouts.ReadTotalTimeoutConstant = sub1(MAXDWORD);
    if (is_zero(::SetCommState(handle, &state)) ||
        is_zero(::SetCommTimeouts(handle, &timeouts)))
    {
        native = file_error();
        return false;
    }

    native = 0;
    return true;
}

// Modem lines are applied by configure.
static bool apply_modem(native_socket, const serial_options&,
    int& native) NOEXCEPT
{
    native = 0;
    return true;
}

static bool set_modem(native_socket socket, bool dtr, bool value,
    int& native) NOEXCEPT
{
    const auto function = dtr ? (value ? SETDTR : CLRDTR) :
        (value ? SETRTS : CLRRTS);

    native = is_zero(::EscapeCommFunction(to_handle(socket), function)) ?
        file_error() : 0;
    return is_zero(native);
}

static bool flush_device(native_socket socket, int& native) NOEXCEPT
{
    native = is_zero(::PurgeComm(to_handle(socket),
        PURGE_RXCLEAR | PURGE_TXCLEAR)) ? file_error() : 0;
    return is_zero(native);
}

static bool drain_device(native_socket socket, int& native) NOEXCEPT
{
    native = is_zero(::FlushFileBuffers(to_handle(socket))) ?
        file_error() : 0;
    return is_zero(native);
}

#else

static int file_error() NOEXCEPT
{
    return errno;
}

// A modem line the device does not implement (e.g. a pseudoterminal).
static bool is_unsupported(int native) NOEXCEPT
{
    return native == ENOTTY || native == EINVAL || native == ENOTSUP ||
        native == EOPNOTSUPP;
}

static native_socket open_device(const std::string& device,
    int& native) NOEXCEPT
{
    const auto handle = ::open(device.c_str(),
        O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);

    if (handle == invalid_socket)
    {
        native = file_error();
        return handle;
    }

    // Exclusive use, where supported.
    ::ioctl(handle, TIOCEXCL);
    native = 0;
    return handle;
}

static tcflag_t to_size(uint8_t bits) NOEXCEPT
{
    switch (bits)
    {
        case 5:
            return CS5;
        case 6:
            return CS6;
        case 7:
            return CS7;
        default:
            return CS8;
    }
}

#if defined(HAVE_APPLE)
// Rates of the termios interface, others require the IOSSIOSPEED ioctl.
static bool is_standard(uint32_t rate) NOEXCEPT
{
    switch (rate)
    {
        case 50: case 75: case 110: case 134: case 150: case 200: case 300:
        case 600: case 1200: case 1800: case 2400: case 4800: case 7200:
        case 9600: case 14400: case 19200: case 28800: case 38400:
        case 57600: case 76800: case 115200: case 230400:
            return true;
        default:
            return false;
    }
}
#endif

// Raw bytes, no line discipline. A read waits for one byte (nonblocking).
static bool configure(native_socket handle, const serial_options& options,
    int& native) NOEXCEPT
{
    termios term{};
    if (!is_zero(::tcgetattr(handle, &term)))
    {
        native = file_error();
        return false;
    }

    constexpr tcflag_t input = IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR |
        IGNCR | ICRNL | IXON | IXOFF | IXANY | INPCK;
    constexpr tcflag_t local = ECHO | ECHONL | ICANON | ISIG | IEXTEN;
    constexpr tcflag_t control = CSIZE | PARENB | PARODD | CSTOPB | CRTSCTS;
    constexpr tcflag_t output = OPOST;
    term.c_iflag &= ~input;
    term.c_oflag &= ~output;
    term.c_lflag &= ~local;
    term.c_cflag &= ~control;
    term.c_cflag |= CREAD | CLOCAL | to_size(options.data_bits);

    if (options.parity != parity_type::none)
        term.c_cflag |= PARENB;

    if (options.parity == parity_type::odd)
        term.c_cflag |= PARODD;

    if (options.stop_bits == stop_type::two)
        term.c_cflag |= CSTOPB;

    if (options.flow_control == flow_type::hardware)
        term.c_cflag |= CRTSCTS;

    term.c_cc[VMIN] = 1;
    term.c_cc[VTIME] = 0;

#if defined(HAVE_LINUX)
    if (!is_zero(::tcsetattr(handle, TCSANOW, &term)) ||
        !set_speed(handle, options.baud_rate, native))
    {
        native = is_zero(native) ? file_error() : native;
        return false;
    }
#elif defined(HAVE_APPLE)
    const auto standard = is_standard(options.baud_rate);
    if (standard)
        ::cfsetspeed(&term, options.baud_rate);

    speed_t speed{ options.baud_rate };
    if (!is_zero(::tcsetattr(handle, TCSANOW, &term)) || (!standard &&
        !is_zero(::ioctl(handle, IOSSIOSPEED, &speed))))
    {
        native = file_error();
        return false;
    }
#else
    if (!is_zero(::cfsetspeed(&term, options.baud_rate)) ||
        !is_zero(::tcsetattr(handle, TCSANOW, &term)))
    {
        native = file_error();
        return false;
    }
#endif

    native = 0;
    return true;
}

static bool set_modem(native_socket handle, bool dtr, bool value,
    int& native) NOEXCEPT
{
    int bits = dtr ? TIOCM_DTR : TIOCM_RTS;
    if (!is_zero(::ioctl(handle, value ? TIOCMBIS : TIOCMBIC, &bits)))
    {
        native = file_error();
        return false;
    }

    native = 0;
    return true;
}

// Request to send is controlled by hardware flow control when configured.
static bool apply_modem(native_socket handle, const serial_options& options,
    int& native) NOEXCEPT
{
    if (!set_modem(handle, true, options.dtr, native) &&
        !is_unsupported(native))
        return false;

    if (options.flow_control != flow_type::hardware &&
        !set_modem(handle, false, options.rts, native) &&
        !is_unsupported(native))
        return false;

    native = 0;
    return true;
}

static bool flush_device(native_socket handle, int& native) NOEXCEPT
{
    native = is_zero(::tcflush(handle, TCIOFLUSH)) ? 0 : file_error();
    return is_zero(native);
}

static bool drain_device(native_socket handle, int& native) NOEXCEPT
{
    while (!is_zero(::tcdrain(handle)))
    {
        native = file_error();
        if (native != EINTR)
            return false;
    }

    native = 0;
    return true;
}

#endif

// serial_options
// ----------------------------------------------------------------------------

bool serial_options::is_valid() const NOEXCEPT
{
    return !is_zero(baud_rate) && data_bits >= 5u && data_bits <= 8u;
}

// serial
// ----------------------------------------------------------------------------

serial::serial(const executor& executor) NOEXCEPT
  : executor_(executor), descriptor_(make_descriptor(executor))
{
}

serial::serial(serial&& other) NOEXCEPT
  : executor_(other.executor_), descriptor_(std::move(other.descriptor_))
{
    other.descriptor_ = make_descriptor(other.executor_);
}

serial& serial::operator=(serial&& other) NOEXCEPT
{
    if (this != &other)
    {
        close();
        executor_ = other.executor_;
        descriptor_ = std::move(other.descriptor_);
        other.descriptor_ = make_descriptor(other.executor_);
    }

    return *this;
}

serial::~serial() NOEXCEPT
{
    close();
}

std::string serial::to_device(const std::string& name) NOEXCEPT
{
#if defined(HAVE_WINDOWS)
    return name.starts_with("\\\\") ? name : "\\\\.\\" + name;
#else
    return name;
#endif
}

serial::executor_type serial::get_executor() const NOEXCEPT
{
    return executor_;
}

bool serial::is_open() const NOEXCEPT
{
    return descriptor_->handle != invalid_socket;
}

serial::native_handle_type serial::native_handle() const NOEXCEPT
{
    return static_cast<native_handle_type>(descriptor_->handle);
}

void serial::open(const std::string& name, const serial_options& options,
    code& ec) NOEXCEPT
{
    if (is_open())
    {
        ec = error::connect_failed;
        return;
    }

    if (!options.is_valid())
    {
        ec = error::invalid_configuration;
        return;
    }

    int native{};
    const auto handle = open_device(to_device(name), native);
    if (handle == invalid_socket)
    {
        ec = to_code(native);
        return;
    }

    if (!configure(handle, options, native) ||
        !apply_modem(handle, options, native) ||
        !backend_of(executor_).attach(descriptor_, handle, native))
    {
        close_file(handle);
        ec = to_code(native);
        return;
    }

    ec = error::success;
}

void serial::set_options(const serial_options& options, code& ec) NOEXCEPT
{
    if (!is_open())
    {
        ec = error::bad_stream;
        return;
    }

    if (!options.is_valid())
    {
        ec = error::invalid_configuration;
        return;
    }

    int native{};
    const auto handle = descriptor_->handle;
    ec = configure(handle, options, native) &&
        apply_modem(handle, options, native) ? code{ error::success } :
        to_code(native);
}

void serial::set_dtr(bool value, code& ec) NOEXCEPT
{
    do_modem(true, value, ec);
}

void serial::set_rts(bool value, code& ec) NOEXCEPT
{
    do_modem(false, value, ec);
}

void serial::flush(code& ec) NOEXCEPT
{
    if (!is_open())
    {
        ec = error::bad_stream;
        return;
    }

    int native{};
    flush_device(descriptor_->handle, native);
    ec = to_code(native);
}

void serial::drain(code& ec) NOEXCEPT
{
    if (!is_open())
    {
        ec = error::bad_stream;
        return;
    }

    int native{};
    drain_device(descriptor_->handle, native);
    ec = to_code(native);
}

void serial::close(code& ec) NOEXCEPT
{
    if (is_open())
        backend_of(executor_).close(*descriptor_);

    ec = error::success;
}

void serial::close() NOEXCEPT
{
    code ignore{};
    close(ignore);
}

void serial::cancel(code& ec) NOEXCEPT
{
    if (!is_open())
    {
        ec = error::bad_stream;
        return;
    }

    backend_of(executor_).cancel(*descriptor_);
    ec = error::success;
}

// private
void serial::do_modem(bool dtr, bool value, code& ec) NOEXCEPT
{
    if (!is_open())
    {
        ec = error::bad_stream;
        return;
    }

    int native{};
    set_modem(descriptor_->handle, dtr, value, native);
    ec = to_code(native);
}

// private
void serial::do_read(mutable_buffers&& buffers, io_handler&& handler) NOEXCEPT
{
    if (!is_open())
    {
        post_result(executor_, handler, error::bad_stream);
        return;
    }

    constexpr auto kind = operation::kind::read;
    const auto op = new operation{ kind, descriptor_, executor_ };
    op->handler = std::move(handler);
    op->requested = total_size(buffers);
#if defined(HAVE_WINDOWS)
    op->buffers = to_native(buffers);
#else
    op->in = std::move(buffers);
#endif
    backend_of(executor_).start(op);
}

// private
void serial::do_write(const_buffers&& buffers, io_handler&& handler) NOEXCEPT
{
    if (!is_open())
    {
        post_result(executor_, handler, error::bad_stream);
        return;
    }

    constexpr auto kind = operation::kind::write;
    const auto op = new operation{ kind, descriptor_, executor_ };
    op->handler = std::move(handler);
    op->requested = total_size(buffers);
#if defined(HAVE_WINDOWS)
    op->buffers = to_native(buffers);
#else
    op->out = std::move(buffers);
#endif
    backend_of(executor_).start(op);
}

BC_POP_WARNING()
BC_POP_WARNING()

} // namespace io
} // namespace network
} // namespace libbitcoin
