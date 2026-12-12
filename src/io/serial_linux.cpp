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
#include <asm/ioctls.h>
#include <asm/termbits.h>
#include <sys/ioctl.h>
#include "native.hpp"

// powerpc has no termios2, its termios carries the speeds.
#if defined(TCGETS2)
    #define TERMIOS termios2
    #define GET_TERMIOS TCGETS2
    #define SET_TERMIOS TCSETS2
#else
    #define TERMIOS termios
    #define GET_TERMIOS TCGETS
    #define SET_TERMIOS TCSETS
#endif

// glibc takes an unsigned long ioctl request, musl takes an int.
#if defined(__GLIBC__)
    using ioctl_request = unsigned long;
#else
    using ioctl_request = int;
#endif

namespace libbitcoin {
namespace network {
namespace io {
namespace detail {

bool set_speed(native_socket handle, uint32_t rate, int& native) NOEXCEPT
{
    struct TERMIOS term{};
    if (::ioctl(handle, static_cast<ioctl_request>(GET_TERMIOS), &term) != 0)
    {
        native = errno;
        return false;
    }

    term.c_cflag &= ~static_cast<tcflag_t>(CBAUD | (CBAUD << IBSHIFT));
    term.c_cflag |= static_cast<tcflag_t>(BOTHER | (BOTHER << IBSHIFT));
    term.c_ispeed = rate;
    term.c_ospeed = rate;
    if (::ioctl(handle, static_cast<ioctl_request>(SET_TERMIOS), &term) != 0)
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

#undef TERMIOS
#undef GET_TERMIOS
#undef SET_TERMIOS

#endif
