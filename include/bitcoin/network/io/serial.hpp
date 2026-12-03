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
#ifndef LIBBITCOIN_NETWORK_IO_SERIAL_HPP
#define LIBBITCOIN_NETWORK_IO_SERIAL_HPP

#include <functional>
#include <memory>
#include <bitcoin/network/error.hpp>
#include <bitcoin/network/io/buffer.hpp>
#include <bitcoin/network/io/context.hpp>
#include <bitcoin/network/io/socket.hpp>

namespace libbitcoin {
namespace network {
namespace io {

/// Serial port line settings (default 115200 8N1, no flow control).
struct BCT_API serial_options
{
    enum class parity_type
    {
        none,
        odd,
        even
    };

    enum class stop_type
    {
        one,
        two
    };

    enum class flow_type
    {
        none,
        hardware
    };

    /// Bits per second, any rate the device accepts.
    uint32_t baud_rate{ 115'200 };

    /// Bits per character, five through eight.
    uint8_t data_bits{ 8 };

    parity_type parity{ parity_type::none };
    stop_type stop_bits{ stop_type::one };
    flow_type flow_control{ flow_type::none };

    /// Data terminal ready asserted (else cleared) as options are applied.
    bool dtr{ true };

    /// Request to send asserted (else cleared) as options are applied,
    /// unless controlled by hardware flow control.
    bool rts{ true };

    /// The rate is nonzero and the data bits are five through eight.
    bool is_valid() const NOEXCEPT;
};

/// Not thread safe. Serial port byte stream. Asynchronous operations complete
/// on executor, with operation_canceled if canceled or closed first, and a
/// read completes with the bytes available (at least one). One read and one
/// write may be pending at a time.
class BCT_API serial
{
public:
    DELETE_COPY(serial);

    using executor_type = executor;
    using native_handle_type = io::native_handle;
    using io_handler = std::function<void(const code&, size_t)>;

    explicit serial(const executor& executor) NOEXCEPT;
    serial(serial&& other) NOEXCEPT;
    serial& operator=(serial&& other) NOEXCEPT;

    /// Closes the port.
    ~serial() NOEXCEPT;

    /// The device path of the port name, "\\.\" prefixed on windows unless
    /// already a device path (required for COM10 and above).
    static std::string to_device(const std::string& name) NOEXCEPT;

    executor_type get_executor() const NOEXCEPT;
    bool is_open() const NOEXCEPT;
    native_handle_type native_handle() const NOEXCEPT;

    /// Open the port for exclusive use and apply the options, closed if any
    /// step fails. Data terminal ready and request to send are applied only
    /// where the device supports them.
    void open(const std::string& name, const serial_options& options,
        code& ec) NOEXCEPT;

    /// Apply the options to the open port (a rate change applies at once).
    void set_options(const serial_options& options, code& ec) NOEXCEPT;

    /// Assert or clear data terminal ready.
    void set_dtr(bool value, code& ec) NOEXCEPT;

    /// Assert or clear request to send.
    void set_rts(bool value, code& ec) NOEXCEPT;

    /// Discard received bytes not read and written bytes not sent.
    void flush(code& ec) NOEXCEPT;

    /// Block until written bytes are sent.
    void drain(code& ec) NOEXCEPT;

    void close(code& ec) NOEXCEPT;
    void cancel(code& ec) NOEXCEPT;

    /// Close, ignoring any error (as destruction).
    void close() NOEXCEPT;

    template <typename Buffers>
    void async_read_some(const Buffers& buffers,
        io_handler&& handler) NOEXCEPT;

    template <typename Buffers>
    void async_write_some(const Buffers& buffers,
        io_handler&& handler) NOEXCEPT;

private:
    void do_read(mutable_buffers&& buffers, io_handler&& handler) NOEXCEPT;
    void do_write(const_buffers&& buffers, io_handler&& handler) NOEXCEPT;
    void do_modem(bool dtr, bool value, code& ec) NOEXCEPT;

    executor executor_;
    std::shared_ptr<detail::descriptor> descriptor_;
};

} // namespace io
} // namespace network
} // namespace libbitcoin

#include <bitcoin/network/impl/io/serial.ipp>

#endif
