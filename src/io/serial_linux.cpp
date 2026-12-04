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
#include <bitcoin/network/define.hpp>

#if defined(HAVE_LINUX)

// The kernel termios2 interface conflicts with <termios.h>, so it is isolated
// in this translation unit (native.hpp does not include <termios.h>).
#include <cerrno>
#include <asm/termbits.h>
#include <sys/ioctl.h>
#include "native.hpp"

namespace libbitcoin {
namespace network {
namespace io {
namespace detail {

bool set_speed(native_socket handle, uint32_t rate, int& native) NOEXCEPT
{
    struct termios2 term{};
    if (::ioctl(handle, TCGETS2, &term) != 0)
    {
        native = errno;
        return false;
    }

    term.c_cflag &= ~static_cast<tcflag_t>(CBAUD | (CBAUD << IBSHIFT));
    term.c_cflag |= static_cast<tcflag_t>(BOTHER | (BOTHER << IBSHIFT));
    term.c_ispeed = rate;
    term.c_ospeed = rate;
    if (::ioctl(handle, TCSETS2, &term) != 0)
    {
        native = errno;
        return false;
    }

    native = 0;
    return true;
}

} // namespace detail
} // namespace io
} // namespace network
} // namespace libbitcoin

#endif
