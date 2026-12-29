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
#include <bitcoin/network/channels/channel_sl.hpp>

#include <bitcoin/network/channels/channel_http.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/messages/sl/registry.hpp>

namespace libbitcoin {
namespace network {

using namespace system;
using namespace messages::sl;
using namespace std::placeholders;

// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// Start/stop/resume (started upon create).
// ----------------------------------------------------------------------------

// This should not be called internally.
void channel_sl::stopping(const code& ec) NOEXCEPT
{
    BC_ASSERT(stranded());
    channel_http::stopping(ec);
    dispatcher_.stop(ec);
}

// Properties.
// ----------------------------------------------------------------------------

bool channel_sl::handshaked() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return handshaked_;
}

void channel_sl::set_handshaked() NOEXCEPT
{
    BC_ASSERT(stranded());
    handshaked_ = true;
}

http::body::value_type channel_sl::default_body() const NOEXCEPT
{
    // There is no forwarding constructor so assign and move.
    http::body::value_type value{};
    value = http::sl_value
    {
        .maximum = options().maximum_request,
        .exact = true
    };

    return value;
}

std::string_view channel_sl::subprotocol() const NOEXCEPT
{
    return "stratum-local";
}

// Read cycle.
// ----------------------------------------------------------------------------

void channel_sl::handle_receive(const code& ec, size_t bytes,
    const http::request_ptr& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    // The frame carries parse fault detail (the read code is generic).
    const auto& body = request->body();
    if (ec && (websocket() || downgraded()) && !stopped() &&
        body.contains<http::sl_value>())
    {
        const auto& fault = body.get<http::sl_value>().fault;
        LOGR("Stratum read failure [" << endpoint() << "] "
            << (fault ? fault : ec).message());

        stop(fault ? fault : ec);
        return;
    }

    channel_http::handle_receive(ec, bytes, request);
}

void channel_sl::dispatch(const http::request_ptr& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    // The service is websocket or tcp, a request without upgrade is refused.
    if (!websocket() && !downgraded())
    {
        if (!authorized())
        {
            unauthorized(*request);
            return;
        }

        http::response out{ http::status::upgrade_required, request->version() };
        out.keep_alive(false);
        out.prepare_payload();
        channel_http::send(std::move(out),
            std::bind(&channel_sl::handle_refused,
                shared_from_base<channel_sl>(), _1));
        return;
    }

    // Tcp carries no credential, only the websocket upgrade authorizes.
    if (downgraded() && !authorized())
    {
        stop(error::unauthorized);
        return;
    }

    const auto& body = request->body();
    if (!body.contains<http::sl_value>())
    {
        stop(error::invalid_message);
        return;
    }

    // An unknown union tag is rejected.
    const auto& in = body.get<http::sl_value>();
    const auto index = in.index;
    if (index == registry::unknown)
    {
        stop(error::unknown_message);
        return;
    }

    // Registration precedes all other messages and is not repeated. A share
    // that precedes it is dispatched, as each share is answered.
    const auto handshake = index < registry::handshakes;
    const auto unregistered = !handshaked_ &&
        index == registry::index_of<submit_share>();

    if (handshake == handshaked_ && !unregistered)
    {
        stop(error::protocol_violation);
        return;
    }

    LOGX("Recv " << registry::commands().at(index) << " from ["
        << endpoint() << "].");

    open_gate();

    // Notify subscribers of the new message.
    const auto code = dispatcher_.notify(rpc::request_t
    {
        .method = std::string{ registry::commands().at(index) },
        .params = { rpc::array_t{ in.payload } }
    });

    close_gate();

    if (code)
        stop(code);
}

// private
void channel_sl::handle_refused(const code& ec) NOEXCEPT
{
    BC_ASSERT(stranded());
    stop(ec ? ec : code{ error::channel_dropped });
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
