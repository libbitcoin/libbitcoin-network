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
#include <bitcoin/network/channels/channel_http.hpp>

#include <bitcoin/network/channels/channel.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>

namespace libbitcoin {
namespace network {

#define CASE_REQUEST_TO_MODEL(verb_, request_, model_) \
case verb::verb_: \
    model_.method = #verb_; \
    model_.params = { rpc::array_t{ rpc::any_t{ \
        http::method::tag_request<verb::verb_>(request_) } } }; \
    break

using namespace system;
using namespace network::http;
using namespace std::placeholders;

// local
// Status answering request that parser rejects (rfc9112 5.1, 6.3).
inline status to_status(const code& ec) NOEXCEPT
{
    if (ec == error::header_limit)
        return status::request_header_fields_too_large;

    if (ec == error::body_limit || ec == error::buffer_overflow)
        return status::payload_too_large;

    if (ec == error::bad_method)
        return status::not_implemented;

    if (ec == error::bad_content_encoding || ec == error::unexpected_body)
        return status::unsupported_media_type;

    if (ec == error::bad_line_ending
        || ec == error::bad_target
        || ec == error::bad_version
        || ec == error::bad_field
        || ec == error::bad_value
        || ec == error::bad_content_length
        || ec == error::bad_transfer_encoding
        || ec == error::bad_chunk
        || ec == error::bad_chunk_extension
        || ec == error::bad_obs_fold
        || ec == error::multiple_content_length)
        return status::bad_request;

    return status::unknown;
}

// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// Start/stop/resume (started upon create).
// ----------------------------------------------------------------------------

// This should not be called internally, as derived rely on stop() override.
void channel_http::stopping(const code& ec) NOEXCEPT
{
    BC_ASSERT(stranded());
    authorization_->stop();
    channel::stopping(ec);
    dispatcher_.stop(ec);
}

// Authorization is timed from the first resume, independent of pause.
void channel_http::resume() NOEXCEPT
{
    BC_ASSERT(stranded());
    channel::resume();

    if (stopped() || authorized_ || std::exchange(timed_, true) ||
        is_zero(options_.authorize_timeout().count()))
        return;

    authorization_->start(std::bind(&channel_http::handle_authorization,
        shared_from_base<channel_http>(), _1));
}

void channel_http::handle_authorization(const code& ec) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped() || ec == error::operation_canceled)
        return;

    stop(ec ? ec : code{ error::channel_timeout });
}

// Read cycle.
// ----------------------------------------------------------------------------
// Failure to call receive() after successful message handling stalls channel.

void channel_http::receive() NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped() || reading_)
        return;

    reading_ = true;
    const auto in = create_request();
    auto& buffer = request_buffer();
    const auto minimum = options().minimum_buffer;
    if (buffer.capacity() > minimum && buffer.size() <= minimum)
    {
        buffer.shrink_to_fit();
        buffer.reserve(minimum);
    }

    read(buffer, *in,
        std::bind(&channel_http::handle_receive,
            shared_from_base<channel_http>(), _1, _2, in));
}

void channel_http::handle_receive(const code& ec, size_t LOG_ONLY(bytes),
    const http::request_ptr& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped())
    {
        LOGQ("Http read abort [" << endpoint() << "].");
        return;
    }

    head_ = request->method() == verb::head;

    if (ec == error::upgrade)
    {
        reading_ = false;

        if (!admit(*request))
            return;

        // Basic authorization is carried by the upgrade request headers.
        set_authorized(*request);

        // Refuse an unauthorized upgrade unless authorization is in-band.
        if (!authorized() && !in_band_)
        {
            unauthorized(*request);
            return;
        }

        // Accept sends 101 and switches socket to ws framing.
        // Don't dispatch upgrade request, accept and restart.
        reading_ = true;
        accept_websocket(request_buffer(), *request, subprotocol(),
            std::bind(&channel_http::handle_upgrade,
                shared_from_base<channel_http>(), _1));
        return;
    }

    if (ec)
    {
        // Don't log common conditions.
        if (ec != error::end_of_stream && ec != error::operation_canceled)
        {
            LOGR("Http read failure [" << endpoint() << "] "
                << ec.message());
        }

        // A request rejected by the parser is answered before the close.
        const auto result = to_status(ec);
        if (result != status::unknown && !websocket() && !downgraded())
        {
            send_status(result, ec);
            return;
        }

        reject(ec, *request);
        return;
    }

    LOGX(log_message(*request, bytes));

    reading_ = false;

    // Websocket and downgraded requests are synthesized (no headers).
    if (!websocket() && !downgraded())
    {
        if (!admit(*request))
            return;

        set_authorized(*request);
    }

    dispatch(request);
}

// private
void channel_http::handle_upgrade(const code& ec) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped())
        return;

    reading_ = false;

    if (ec)
    {
        stop(ec);
        return;
    }

    receive();
}

// Wrap the http request as a tagged verb request and dispatch by type.
void channel_http::dispatch(const request_ptr& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Subscribers notified in attach order, claiming subscriber informs
    // subsequent subscribers (e.g. terminal default responder).
    claimed_ = false;

    // Basic authorization carried by http headers. ws frames and tcp messages
    // carry none, so authorization is dispatched to protocol. A cors preflight
    // carries no credentials.
    const auto preflight = request->method() == verb::options &&
        to_bool(request->count(field::access_control_request_method));

    if (!websocket() && !downgraded() && !authorized() && !preflight)
    {
        unauthorized(*request);
        return;
    }

    const auto& value = request->body();
    if (value.contains<rpc::request>())
    {
        const auto& body = value.get<rpc::request>();
        const auto batched = body.batch || body.changed;

        // An invalid batched element is answered and the batch read on.
        if (const auto fault = to_fault(body))
        {
            if (batched && !websocket())
                refuse(fault, *request);
            else
                reject(fault, *request);

            return;
        }

        // Batch not supported over ws. Batching amortizes http request
        // overhead, which ws does not incur, so pipelining obtains same result
        // without confining set to single frame.
        if (websocket() && batched)
        {
            reject(error::jsonrpc_batch_unsupported, *request);
            return;
        }
    }

    rpc::request_t model{};
    switch (request.get()->method())
    {
        CASE_REQUEST_TO_MODEL(get, request, model);
        CASE_REQUEST_TO_MODEL(head, request, model);
        CASE_REQUEST_TO_MODEL(post, request, model);
        CASE_REQUEST_TO_MODEL(put, request, model);
        CASE_REQUEST_TO_MODEL(delete_, request, model);
        CASE_REQUEST_TO_MODEL(trace, request, model);
        CASE_REQUEST_TO_MODEL(options, request, model);
        CASE_REQUEST_TO_MODEL(connect, request, model);
        CASE_REQUEST_TO_MODEL(websocket, request, model);
        CASE_REQUEST_TO_MODEL(stream, request, model);

        default:
        CASE_REQUEST_TO_MODEL(unknown, request, model);
    }

    open_gate();
    const auto code = dispatcher_.notify(model);
    close_gate();

    if (code)
        stop(code);
}

// request helpers
// ----------------------------------------------------------------------------

flat_buffer& channel_http::request_buffer() NOEXCEPT
{
    BC_ASSERT(stranded());
    return request_buffer_;
}

body::value_type channel_http::default_body() const NOEXCEPT
{
    // There is no forwarding constructor so assign and move.
    body::value_type value{};
    value = json_value{};
    return value;
}

std::string_view channel_http::subprotocol() const NOEXCEPT
{
    return {};
}

bool channel_http::lax_params() const NOEXCEPT
{
    return false;
}

bool channel_http::lax_named() const NOEXCEPT
{
    return false;
}

bool channel_http::lax_batch() const NOEXCEPT
{
    return false;
}

status channel_http::to_rpc_status(const rpc::response_t&) const NOEXCEPT
{
    return status::ok;
}

// private
// Lax json-rpc allowed only where service tolerates it.
code channel_http::to_fault(const rpc::request& body) const NOEXCEPT
{
    if (body.fault)
        return body.fault;

    if (body.lax_params && !lax_params())
        return error::jsonrpc_params_not_collection;

    if (body.lax_named && !lax_named())
        return error::jsonrpc_v1_requires_array_params;

    if (body.lax_batch && !lax_batch())
        return error::jsonrpc_batch_requires_v2;

    return {};
}

// private
request_ptr channel_http::create_request() const NOEXCEPT
{
    BC_ASSERT(stranded());

    // ws reader requires body preselected, and json-rpc body also implies
    // detection. http parse discards it (replaced by parser).
    const auto out = to_shared<request>();
    out->body() = default_body();

    if (websocket())
        out->method(verb::websocket);

    return out;
}

// Send/notify.
// ----------------------------------------------------------------------------

void channel_http::send(response&& response, result_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    std::string message{ LOG_ONLY(log_message(response)) };
    const auto eof = response.need_eof();

    write(std::move(response),
        std::bind(&channel_http::handle_send,
            shared_from_base<channel_http>(), _1, _2, eof, std::move(message),
                std::move(handler)), head_);
}

void channel_http::notify(response&& notification,
    result_handler&& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    // A downgraded channel is full duplex, as is a websocket.
    BC_ASSERT(websocket() || downgraded());

    std::string message{ LOG_ONLY(log_message(notification)) };

    proxy::notify(std::move(notification),
        std::bind(&channel_http::handle_send,
            shared_from_base<channel_http>(), _1, _2, false, std::move(message),
                std::move(handler)));
}

void channel_http::handle_send(const code& ec, size_t LOG_ONLY(bytes),
    bool eof, const std::string& LOG_ONLY(message),
    const result_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (ec) stop(ec);

    // Do not log websocket sends as it creates log subscription feedback loop.
    if (!websocket()) { LOGX(replace_copy(message, "%1%", serialize(bytes))); }

    handler(ec);

    if (!ec && eof && !stopped())
        stop(error::channel_dropped);
}

// unauthorized helpers
// ----------------------------------------------------------------------------

bool channel_http::authorized() const NOEXCEPT
{
    return authorized_;
}

void channel_http::set_authorized(const hash_digest& digest) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (!authorized_)
    {
        authorized_ = options_.authorized(digest);
        if (authorized_)
        {
            digest_ = digest;
            authorization_->stop();
        }
    }
}

void channel_http::set_authorized(const request& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (!authorized_)
    {
        const std::string authorization{ request[field::authorization] };
        set_authorized(sha256_hash(authorization));
    }
}

bool channel_http::permitted(const std::string& method) const NOEXCEPT
{
    return !options_.authorize() || options_.permitted(digest_, method);
}

bool channel_http::claimed() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return claimed_;
}

void channel_http::set_claimed() NOEXCEPT
{
    BC_ASSERT(stranded());
    claimed_ = true;
}

// private
// Name may be defined by more than one attached interface (override), so names
// accumulated by token, first registration winning.
bool channel_http::registered(const std::string_view& name) const NOEXCEPT
{
    for (auto at = methods_.find(name); at != std::string::npos;
        at = methods_.find(name, at + name.size()))
    {
        const auto tail = at + name.size();
        if ((is_zero(at) || methods_.at(sub1(at)) == ' ') &&
            (tail == methods_.size() || methods_.at(tail) == ' '))
            return true;
    }

    return false;
}

void channel_http::register_methods(const std::string_view& names) NOEXCEPT
{
    BC_ASSERT(stranded());

    for (size_t start{}; start < names.size();)
    {
        const auto end = names.find(' ', start);
        const auto name = names.substr(start, end - start);

        if (!name.empty() && !registered(name))
        {
            if (!methods_.empty())
                methods_.push_back(' ');

            methods_.append(name);
        }

        if (end == std::string_view::npos)
            break;

        start = add1(end);
    }
}

const std::string& channel_http::methods() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return methods_;
}

void channel_http::allow(const std::string_view& verb) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (verb.empty() || allowed_.find(verb) != std::string::npos)
        return;

    if (!allowed_.empty())
        allowed_.append(", ");

    allowed_.append(verb);
}

const std::string& channel_http::allowed() const NOEXCEPT
{
    BC_ASSERT(stranded());
    return allowed_;
}

void channel_http::handle_rejected(const code& ec,
    const code& reason) NOEXCEPT
{
    BC_ASSERT(stranded());
    stop(ec ? ec : reason);
}

// protected
void channel_http::unauthorized(const request& request) NOEXCEPT
{
    BC_ASSERT(stranded());
    response out{ status::unauthorized, request.version() };
    out.set(field::www_authenticate, challenge);

    // An allowed origin may read the status of its cross-origin request.
    if (to_bool(request.count(field::origin)) &&
        is_allowed_origin(request, request.version()))
    {
        out.set(field::access_control_allow_origin, request[field::origin]);
        out.set(field::vary, "origin");
    }

    send(std::move(out),
        std::bind(&channel_http::handle_rejected,
            shared_from_base<channel_http>(), _1, error::unauthorized));
}

// private
// Closes channel.
void channel_http::send_status(status result, const code& reason) NOEXCEPT
{
    BC_ASSERT(stranded());
    response out{ result, version_1_1 };
    out.keep_alive(false);
    out.prepare_payload();
    send(std::move(out),
        std::bind(&channel_http::handle_rejected,
            shared_from_base<channel_http>(), _1, reason));
}

// private
// Json-rpc request that fails to parse or validate is answered before close,
// with its id where obtained.
void channel_http::reject(const code& ec, const request& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    const auto& value = request.body();
    const auto parse = error::is_parse_fault(ec);
    const auto enveloped = !websocket() && !downgraded();
    if (!value.contains<rpc::request>())
    {
        if (parse && enveloped)
            send_status(status::bad_request, ec);
        else
            stop(ec);

        return;
    }

    if (!parse && !error::is_request_fault(ec))
    {
        stop(ec);
        return;
    }

    if (enveloped)
        set_authorized(request);

    if (enveloped && !authorized())
    {
        unauthorized(request);
        return;
    }

    const auto& body = value.get<rpc::request>();
    const auto& message = body.message;
    const auto versioned = (message.jsonrpc == rpc::version::v1) ||
        (message.jsonrpc == rpc::version::v2);

    // An empty batch is a json-rpc v2 request.
    auto version = versioned ? message.jsonrpc : rpc::version::undefined;
    if (ec == error::jsonrpc_batch_empty)
        version = rpc::version::v2;

    rpc::response_t model
    {
        .jsonrpc = version,
        .id = message.id.value_or(rpc::null_t{}),
        .error = rpc::result_t
        {
            .code = parse ? rpc::reserved::parse_error :
                rpc::reserved::invalid_request,
            .message = ec.message()
        }
    };

    // A batch part, ws frame or tcp message carries no status.
    const auto statused = enveloped && !body.batch && !body.changed;

    const auto result = statused ? to_rpc_status(model) : status::ok;
    response out{ result, request.version() };

    out.set(field::content_type, from_media_type(media_type::application_json));
    out.keep_alive(false);
    out.body() = rpc::response{ {}, std::move(model) };
    out.prepare_payload();
    send(std::move(out),
        std::bind(&channel_http::handle_rejected,
            shared_from_base<channel_http>(), _1, ec));
}

// private
// Batched element that fails to validate is answered as batch part (json-rpc v2
// unless v1), with its id where obtained.
void channel_http::refuse(const code& ec, const request& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    const auto& message = request.body().get<rpc::request>().message;
    const auto v1 = (message.jsonrpc == rpc::version::v1);
    rpc::response_t model
    {
        .jsonrpc = v1 ? rpc::version::v1 : rpc::version::v2,
        .id = message.id.value_or(rpc::null_t{}),
        .error = rpc::result_t
        {
            .code = rpc::reserved::invalid_request,
            .message = ec.message()
        }
    };

    response out{ status::ok, request.version() };
    out.set(field::content_type, from_media_type(media_type::application_json));
    out.keep_alive(request.keep_alive());
    out.body() = rpc::response{ {}, std::move(model) };
    out.prepare_payload();

    // The gate re-arms the read upon release.
    open_gate();
    send(std::move(out), [](const code&) NOEXCEPT {});
    close_gate();
}

// host/origin/target helpers
// ----------------------------------------------------------------------------

// private
// Closes channel if refused.
bool channel_http::admit(const request& request) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (!is_allowed_host(request, request.version()))
    {
        send_status(status::bad_request, error::bad_request);
        return false;
    }

    if (!is_allowed_origin(request, request.version()))
    {
        send_status(status::forbidden, error::forbidden);
        return false;
    }

    if (!is_allowed_target(request))
    {
        send_status(status::bad_request, error::bad_target);
        return false;
    }

    return true;
}

bool channel_http::is_allowed_host(const fields& fields,
    size_t version) const NOEXCEPT
{
    // Disallow unspecified or repeated host.
    // Host header field is mandatory at http 1.1.
    if (fields.count(field::host) > one)
        return false;

    const std::string host{ fields[field::host] };
    if (host.empty() && version >= version_1_1)
        return false;

    return options_.hosts.empty() ||
        config::contains_host(options_.host_names(), host, default_port());
}

bool channel_http::is_allowed_origin(const fields& fields,
    size_t version) const NOEXCEPT
{
    // Allow same-origin and no-origin requests.
    // Origin header field is not available until http 1.1.
    const std::string origin{ fields[field::origin] };
    if (origin.empty() || version < version_1_1)
        return true;

    if (options_.origins.empty())
        return true;

    // Opaque origin is sent as "null", often representing a file: URL.
    if (origin == "null")
        return options_.allow_opaque_origin;

    if (is_same_origin(fields, origin))
        return true;

    return config::contains_origin(options_.origin_names(), origin,
        default_port());
}

bool channel_http::is_allowed_target(const request& request) const NOEXCEPT
{
    const auto& value = request.target();
    return is_origin_form(value) ||
        to_target(value, request.method()) == target::asterisk;
}

// private
uint16_t channel_http::default_port() const NOEXCEPT
{
    return options_.secure() ? default_tls : default_http;
}

// private
bool channel_http::is_same_origin(const fields& fields,
    const std::string& origin) const NOEXCEPT
{
    const auto secured = secure();
    const auto port = secured ? default_tls : default_http;
    const std::string scheme{ secured ? "https://" : "http://" };
    const std::string host{ fields[field::host] };
    const auto self = config::to_normal_host(host, port);
    return config::contains_host(options_.host_names(), host, port) &&
        origin.starts_with(scheme) &&
        self == config::to_normal_origin(origin, port);
}

// log helpers
// ----------------------------------------------------------------------------

std::string channel_http::log_message(const request& request,
    size_t bytes) const NOEXCEPT
{
    if (websocket())
    {
        const std::string scheme = secure() ? "wss" : "ws";
        const std::string size = serialize(bytes);
        return scheme + " (" + size + ") [" + endpoint().to_string() + "] " +
            std::string(request.target());
    }

    if (downgraded())
    {
        const std::string scheme = secure() ? "tls" :
            (noised() ? "noise" : "tcp");
        const std::string size = serialize(bytes);
        return scheme + " (" + size + ") [" + endpoint().to_string() + "]";
    }

    const std::string scheme = secure() ? "https" : "http";
    const std::string method{ request.method_string() };
    const std::string keep = request.keep_alive() ? "keep" : "drop";
    const std::string size = request.chunked() ? "c" : serialize(bytes);
    const std::string accept = split(request[field::accept], ",").front();
    const std::string version = "http/" + serialize(request.version() / 10) +
        "." + serialize(request.version() % 10);

    return scheme + " [" + method + "] " + version + " (" + size + ") " +
        keep + " [" + endpoint().to_string() + "] " +
        "{" + accept + "...} " + std::string(request.target());
}

std::string channel_http::log_message(const response& response) const NOEXCEPT
{
    if (websocket())
    {
        const std::string scheme = secure() ? "wss" : "ws";
        return scheme + " [" + endpoint().to_string() + "]";
    }

    const std::string scheme = secure() ? "https" : "http";
    const std::string status = status_string(response.result());
    const std::string keep = response.keep_alive() ? "keep" : "drop";
    const std::string version = "http/" + serialize(response.version() / 10) +
        "." + serialize(response.version() % 10);

    // %1% is required placeholder for response size (filled by caller).
    return scheme + " [" + status + "] " + version + " (%1%) " +
        keep + " [" + endpoint().to_string() + "] " +
        "{" + std::string(response[field::content_type]) + "}";
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
