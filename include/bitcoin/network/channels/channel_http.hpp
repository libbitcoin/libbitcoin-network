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
#ifndef LIBBITCOIN_NETWORK_CHANNELS_CHANNEL_HTTP_HPP
#define LIBBITCOIN_NETWORK_CHANNELS_CHANNEL_HTTP_HPP

#include <bitcoin/network/channels/channel.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/interfaces/interfaces.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/net/net.hpp>

namespace libbitcoin {
namespace network {

/// Half-duplex reading/writing of http-request/response.
class BCT_API channel_http
  : public channel
{
public:
    typedef std::shared_ptr<channel_http> ptr;
    using options_t = settings_t::http_server;
    using interface = rpc::interface::http;
    using dispatcher = rpc::dispatcher<interface>;

    /// The authentication challenge of an unauthorized response.
    static constexpr std::string_view challenge{ "Basic realm=\"libbitcoin\"" };

    /// Subscribe to message from client (requires strand).
    /// Event handler always invoked on channel strand.
    template <class Request>
    inline void subscribe(auto&& handler) NOEXCEPT
    {
        BC_ASSERT(stranded());
        using signature = interface::signature<Request>;
        dispatcher_.subscribe(std::forward<signature>(handler));
    }

    /// Construct http channel to encapsulate and communicate on socket.
    /// In-band service authorizes after upgrade, so its upgrade is open.
    inline channel_http(const logger& log, const socket::ptr& socket,
        uint64_t identifier, const settings_t& settings,
        const options_t& options, bool in_band=false) NOEXCEPT
      : channel(log, socket, identifier, settings, options),
        options_(options),
        in_band_(in_band),
        authorization_(system::emplace_shared<deadline>(log, socket->strand(),
            options.authorize_timeout())),
        request_buffer_(options.maximum_request),
        authorized_(!options.authorize())
    {
    }

    /// Serialize and write http message to client (requires strand).
    /// The response to a HEAD request is written without its body.
    /// Completion handler always invoked on channel strand.
    void send(http::response&& response,
        result_handler&& handler) NOEXCEPT;

    /// Send without restarting the listener.
    void notify(http::response&& notification,
        result_handler&& handler) NOEXCEPT;

    /// Resume reading from the socket (requires strand).
    void resume() NOEXCEPT override;

    /// Read the next message from the socket (requires strand).
    void receive() NOEXCEPT override;

    /// True if the authorized credential permits the rpc method.
    virtual bool permitted(const std::string& method) const NOEXCEPT;

    /// True if the current request is claimed by a protocol (requires strand).
    virtual bool claimed() const NOEXCEPT;

    /// Latch protocol claim of the current request (requires strand).
    virtual void set_claimed() NOEXCEPT;

    /// Append method names served by an attached protocol (requires strand).
    virtual void register_methods(const std::string_view& names) NOEXCEPT;

    /// The method names served by attached protocols (requires strand).
    virtual const std::string& methods() const NOEXCEPT;

    /// Append http verb allowed by an attached protocol (requires strand).
    virtual void allow(const std::string_view& verb) NOEXCEPT;

    /// The http verbs allowed by attached protocols (requires strand).
    virtual const std::string& allowed() const NOEXCEPT;

    /// True if basic authorization is not required or has been satisfied.
    virtual bool authorized() const NOEXCEPT;

    /// Latch authorization from credential digest (requires strand).
    virtual void set_authorized(const system::hash_digest& digest) NOEXCEPT;

    /// True if host header allowed by configured hosts.
    virtual bool is_allowed_host(const http::fields& fields,
        size_t version) const NOEXCEPT;

    /// True if origin header allowed by configured origins.
    virtual bool is_allowed_origin(const http::fields& fields,
        size_t version) const NOEXCEPT;

    /// True if target is in origin form (or asterisk form for options).
    virtual bool is_allowed_target(
        const http::request& request) const NOEXCEPT;

    /// The http status of an unbatched json-rpc response.
    virtual http::status to_rpc_status(
        const rpc::response_t& model) const NOEXCEPT;

protected:
    /// Stranded handler invoked from stop().
    void stopping(const code& ec) NOEXCEPT override;

    /// Read request buffer (requires strand).
    virtual http::flat_buffer& request_buffer() NOEXCEPT;

    /// Override to set the preselected reader body.
    virtual http::body::value_type default_body() const NOEXCEPT;

    /// Override to select a websocket subprotocol when offered.
    virtual std::string_view subprotocol() const NOEXCEPT;

    /// Override to tolerate json-rpc single value params (electrum laxness).
    virtual bool lax_params() const NOEXCEPT;

    /// Override to tolerate json-rpc v1 named params (bitcoind laxness).
    virtual bool lax_named() const NOEXCEPT;

    /// Override to tolerate json-rpc v1 batch elements (bitcoind laxness).
    virtual bool lax_batch() const NOEXCEPT;

    /// Latch authorization from request headers (requires strand).
    virtual void set_authorized(const http::request& request) NOEXCEPT;

    /// Dispatch request to subscribers by verb type.
    virtual void dispatch(const http::request_ptr& request) NOEXCEPT;

    /// Refuse the request with an authentication challenge (closes channel).
    void unauthorized(const http::request& request) NOEXCEPT;

    /// Handlers.
    virtual void handle_receive(const code& ec, size_t bytes,
        const http::request_ptr& request) NOEXCEPT;
    virtual void handle_send(const code& ec, size_t bytes, bool eof,
        const std::string& message, const result_handler& handler) NOEXCEPT;

private:
    bool registered(const std::string_view& name) const NOEXCEPT;
    bool admit(const http::request& request) NOEXCEPT;
    http::request_ptr create_request() const NOEXCEPT;
    code to_fault(const rpc::request& body) const NOEXCEPT;
    void reject(const code& ec, const http::request& request) NOEXCEPT;
    void refuse(const code& ec, const http::request& request) NOEXCEPT;
    void send_status(http::status result, const code& reason) NOEXCEPT;
    void handle_rejected(const code& ec, const code& reason) NOEXCEPT;
    uint16_t default_port() const NOEXCEPT;
    bool is_same_origin(const http::fields& fields,
        const std::string& origin) const NOEXCEPT;
    std::string log_message(const http::response& response) const NOEXCEPT;
    std::string log_message(const http::request& request,
        size_t bytes) const NOEXCEPT;
    void handle_authorization(const code& ec) NOEXCEPT;
    void handle_upgrade(const code& ec) NOEXCEPT;

    // These are thread safe.
    const options_t& options_;
    const bool in_band_;
    const deadline::ptr authorization_;

    // These are protected by strand.
    http::flat_buffer request_buffer_;
    system::hash_digest digest_{};
    dispatcher dispatcher_{};
    std::string methods_{};
    std::string allowed_{};
    bool reading_{};
    bool claimed_{};
    bool head_{};
    bool timed_{};
    bool authorized_;
};

} // namespace network
} // namespace libbitcoin

#endif
