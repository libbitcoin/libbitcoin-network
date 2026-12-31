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
#ifndef LIBBITCOIN_NETWORK_NET_SOCKET_HPP
#define LIBBITCOIN_NETWORK_NET_SOCKET_HPP

#include <atomic>
#include <deque>
#include <optional>
#include <span>
#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/net/deadline.hpp>
#include <bitcoin/network/noise/noise.hpp>
#include <bitcoin/network/p2ps/p2ps.hpp>
#include <bitcoin/network/settings.hpp>
#include <bitcoin/network/ws/ws.hpp>
#include <bitcoin/network/zmtp/zmtp.hpp>

namespace libbitcoin {
namespace network {

/// The header limit bounds the whole http header.
constexpr size_t maximum_http_header = 16 * 1024;

/// Virtual, thread safe (see comments on accept).
/// Stop is thread safe and idempotent, may be called multiple times.
/// All handlers (except accept) posted to internal strand.
class BCT_API socket
  : public std::enable_shared_from_this<socket>, public reporter,
    protected tracker<socket>
{
public:
    typedef std::shared_ptr<socket> ptr;

    using context = settings::transport;
    using parts_t = std::vector<zmtp::stream::frame>;

    /// Framed zmtp message: packet holds frame heads and unshared parts,
    /// buffers sequence it with shared parts it retains.
    struct zmtp_write_state
    {
        typedef std::shared_ptr<zmtp_write_state> ptr;

        system::data_chunk packet{};
        std::vector<system::chunk_cptr> shared{};
        io::const_buffers buffers{};
    };

    struct parameters
    {
        using duration = steady_clock::duration;

        duration connect_timeout{};
        size_t maximum_request{};
        size_t minimum_buffer{};
        size_t maximum_buffer{};
        socket::context context{};
        zmtp::role role{};
        io::endpoint bind{};
        size_t slot{ max_size_t };
    };

    /// Construct.
    /// -----------------------------------------------------------------------

    DELETE_COPY_MOVE(socket);

    /// Inbound connections (proxied defers the handshake to the acceptor).
    socket(const logger& log, io::context& service,
        const parameters& params, bool proxied=false) NOEXCEPT;

    /// Outbound connections.
    /// Endpoint represents peer or client (non-proxy) that
    /// connector attempted to reach. Address holds copy of
    /// tcp address associated with connection (or empty).
    socket(const logger& log, io::context& service, const parameters& params,
        const config::address& address, const config::endpoint& endpoint,
        bool proxied) NOEXCEPT;

    /// Asserts/logs stopped.
    virtual ~socket() NOEXCEPT;

    /// Stop.
    /// -----------------------------------------------------------------------

    /// Cancel work and close socket, ending any lazy stop (thread safe).
    /// Action deferred to strand, not immediately affected.
    /// Block on threadpool.join() to ensure termination of connection.
    virtual void stop() NOEXCEPT;

    /// Same as stop but closes gracefully, bounded by the connect timeout.
    virtual void lazy_stop() NOEXCEPT;

    /// Wait (all).
    /// -----------------------------------------------------------------------

    /// Monitor peer for close, handler posted to socket strand.
    /// Shares poll timer, so socket is watched or polled, not both.
    virtual void watch(result_handler&& handler) NOEXCEPT;

    /// Check peer for close once after interval (success if open).
    /// Shares watch timer, so socket is watched or polled, not both.
    virtual void poll(result_handler&& handler) NOEXCEPT;

    /// Connect (all).
    /// -----------------------------------------------------------------------

    /// Accept incoming connection, handler posted to *acceptor* strand.
    /// Concurrent calls are NOT thread safe until handler is invoked.
    virtual void accept(io::acceptor& acceptor,
        result_handler&& handler) NOEXCEPT;

    /// Create outbound connection, handler posted to socket strand.
    /// Authority set to connected endpoint unless proxied is set.
    virtual void connect(const io::endpoints& range,
        result_handler&& handler) NOEXCEPT;

    /// Upgrade socket to its configured transport, handler posted
    /// to socket strand. Applied automatically upon accept and
    /// non-proxied connect. Proxied connector must invoke this
    /// once its negotiation has established connection to peer.
    virtual void handshake(result_handler&& handler) NOEXCEPT;

    /// WS (generic, framed).
    /// -----------------------------------------------------------------------

    /// Accept websocket upgrade and any buffered frames (requires strand).
    virtual void accept_websocket(http::flat_buffer& buffer,
        const http::request& request, const std::string_view& protocol,
        result_handler&& handler) NOEXCEPT;

    /// Read framed message from websocket, handler posted to socket strand.
    virtual void ws_read(http::flat_buffer& out,
        count_handler&& handler) NOEXCEPT;

    /// Write buffer as frame to websocket, handler posted to socket strand.
    virtual void ws_write(const io::const_buffer& in, bool binary,
        count_handler&& handler) NOEXCEPT;

    /// TCP (generic, fixed size).
    /// -----------------------------------------------------------------------

    /// Read fixed buffer from tcp socket, handler posted to socket strand.
    virtual void tcp_read(const io::mutable_buffer& out,
        count_handler&& handler) NOEXCEPT;

    /// Write fixed buffer to socket, handler posted to socket strand.
    virtual void tcp_write(const io::const_buffer& in,
        count_handler&& handler) NOEXCEPT;

    /// UDP (datagram).
    /// -----------------------------------------------------------------------

    /// Read one datagram into buffer, handler posted to socket strand.
    virtual void udp_read(const io::mutable_buffer& out,
        count_handler&& handler) NOEXCEPT;

    /// Write buffer as one datagram, handler posted to socket strand.
    virtual void udp_write(const io::const_buffer& in,
        count_handler&& handler) NOEXCEPT;

    /// PEER (TCP: bitcoin p2p).
    /// -----------------------------------------------------------------------

    /// Read peer message from the socket, handler posted to socket strand.
    virtual void peer_read(system::data_chunk& buffer,
        messages::peer::frame& message, count_handler&& handler) NOEXCEPT;

    /// Write peer message to the socket, handler posted to socket strand.
    virtual void peer_write(messages::peer::frame&& message,
        count_handler&& handler) NOEXCEPT;

    /// RPC (TCP: electrum/stratum_v1, WS: btcd, ZMTP: by socket role).
    /// -----------------------------------------------------------------------

    /// Read rpc request from the socket, handler posted to socket strand.
    virtual void rpc_read(http::flat_buffer& buffer, rpc::request& request,
        count_handler&& handler) NOEXCEPT;

    /// Write rpc response to the socket, handler posted to socket strand.
    virtual void rpc_write(rpc::response&& response,
        count_handler&& handler) NOEXCEPT;

    /// Write rpc notification to the socket, handler posted to socket strand.
    virtual void rpc_notify(rpc::request&& notification,
        count_handler&& handler) NOEXCEPT;

    /// BODY (non-http body read/write).
    /// -----------------------------------------------------------------------

    /// Read body request from the socket, handler posted to socket strand.
    virtual void body_read(http::flat_buffer& buffer, http::request& request,
        count_handler&& handler) NOEXCEPT;

    /// Write body response to the socket, handler posted to socket strand.
    virtual void body_write(http::response&& response,
        count_handler&& handler) NOEXCEPT;

    /// Write body notification to the socket, handler posted to socket strand.
    virtual void body_notify(http::request&& notification,
        count_handler&& handler) NOEXCEPT;

    /// Hold writes that fit minimum buffer for next write (strand).
    /// Held write completes when held, before it is written.
    void hold(bool enable) NOEXCEPT;

    /// Complete a write held since hold, if any (strand).
    void settle() NOEXCEPT;

    /// Writes are held (strand).
    bool holding() const NOEXCEPT;

    /// End the hold and write the held writes (strand).
    void release(count_handler&& handler) NOEXCEPT;

    /// HTTP/WS (generic/rpc).
    /// -----------------------------------------------------------------------

    /// Caller-owned parser for progressive (batched) http reads.
    using http_parser = http::parser<true, http::body>;
    using http_parser_ptr = std::shared_ptr<http_parser>;

    /// Latch http vs. tcp from buffered bytes, reading only as required to
    /// decide, handler posted to socket strand. No message is consumed. Tcp
    /// opens with json, or with any byte that cannot open a request if binary.
    virtual void detect(http::flat_buffer& buffer, bool binary,
        count_handler&& handler) NOEXCEPT;

    /// Read http request from the socket, handler posted to socket strand.
    virtual void http_read(http::flat_buffer& buffer, http::request& request,
        count_handler&& handler) NOEXCEPT;

    /// Write http response to the socket, handler posted to socket strand.
    /// The response to a head request is written without its body.
    virtual void http_write(http::response&& response, bool head,
        count_handler&& handler) NOEXCEPT;

    /// HTTP (progressive read/write, for batched json-rpc bodies).
    /// -----------------------------------------------------------------------

    /// Read http request header from the socket (body remains unread).
    virtual void http_read_header(http::flat_buffer& buffer,
        const http_parser_ptr& parser, count_handler&& handler) NOEXCEPT;

    /// Read from the http request body (each message pauses the parse).
    virtual void http_read_some(http::flat_buffer& buffer,
        const http_parser_ptr& parser, count_handler&& handler) NOEXCEPT;

    /// Read the http request body (completes on done or paused parse).
    virtual void http_read_body(http::flat_buffer& buffer,
        const http_parser_ptr& parser, count_handler&& handler) NOEXCEPT;

    /// Write http response header to the socket (body remains unwritten).
    virtual void http_write_header(http::response&& response,
        count_handler&& handler) NOEXCEPT;

    /// Write rpc response part to socket as http chunk data, terminating
    /// chunked body when part closes its batch.
    virtual void rpc_write_chunk(rpc::response&& response,
        count_handler&& handler) NOEXCEPT;

    /// Properties.
    /// -----------------------------------------------------------------------

    /// Get the network threadpool iocontext.
    virtual io::context& service() const NOEXCEPT;

    /// Get the strand of the socket.
    virtual io::strand& strand() NOEXCEPT;

    /// The strand is running in this thread.
    virtual bool stranded() const NOEXCEPT;

    /// Stop has been signaled, work is stopping.
    virtual bool stopped() const NOEXCEPT;

    /// The socket was accepted (vs. connected).
    virtual bool inbound() const NOEXCEPT;

    /// The socket was upgraded to tls.
    virtual bool secure() const NOEXCEPT;

    /// The socket was upgraded to p2ps (the peer is v2).
    virtual bool encrypted() const NOEXCEPT;

    /// The socket was upgraded to native ZMTP (in its role).
    virtual bool zeromq() const NOEXCEPT;

    /// The socket was upgraded to noise (sv2).
    virtual bool noised() const NOEXCEPT;

    /// The socket is udp (datagram), by its context.
    virtual bool datagram() const NOEXCEPT;

    /// The socket was upgraded to a websocket.
    virtual bool websocket() const NOEXCEPT;

    /// Downgraded from http to tcp by the initial json-rpc request.
    virtual bool downgraded() const NOEXCEPT;

    /// The transport has been detected (downgraded is otherwise undefined).
    virtual bool detected() const NOEXCEPT;

    /// Get resolved address of remote host. Established by connection for
    /// incoming and non-proxied outgoing, and by proxied connector or acceptor
    /// for proxied connection (see set_address).
    virtual const config::address& address() const NOEXCEPT;

    /// Get endpoint of intended target, as passed via construct. For incoming
    /// connection this is resolved endpoint of remote.
    virtual const config::endpoint& endpoint() const NOEXCEPT;

    /// Get endpoint of local socket, established by connection. For proxied
    /// connection this is local endpoint of proxy connection.
    virtual const config::endpoint& binding() const NOEXCEPT;

    /// Get the outbound slot, as passed via construct (max_size_t if none).
    virtual size_t slot() const NOEXCEPT;

    /// Set remote host address and endpoint (requires strand).
    /// Proxied acceptor must invoke this once its negotiation has established
    /// connection to peer (see handshake).
    virtual void set_address(const config::address& address) NOEXCEPT;

protected:
    using tcp_t = std::variant
    <
        ref<io::socket>,
        ref<tls::stream>,
        ref<noise::stream>
    >;
    using socket_t = std::variant
    <
        io::socket,
        tls::stream,
        p2ps::stream,
        zmtp::stream,
        noise::stream
    >;

    /// Construct.
    /// -----------------------------------------------------------------------
    socket(const logger& log, io::context& service, const parameters& params,
        const config::address& address, const config::endpoint& endpoint,
        bool proxied, bool inbound) NOEXCEPT;

    /// Variant state (protected by strand).
    /// -----------------------------------------------------------------------

    /// The socket is not upgraded (io::socket).
    bool is_base() const NOEXCEPT;

    /// Variant accessors (protected by strand).
    /// -----------------------------------------------------------------------
    tcp_t get_tcp() NOEXCEPT;
    io::socket& get_base() NOEXCEPT;
    tls::stream& get_tls() NOEXCEPT;
    p2ps::stream& get_p2ps() NOEXCEPT;
    zmtp::stream& get_zmtp() NOEXCEPT;

    /// Variant (ws vs. tcp) helpers (protected by strand).
    /// -----------------------------------------------------------------------
    void async_read(http::flat_buffer& buffer,
        const count_handler& handler) NOEXCEPT;
    void async_read(const io::mutable_buffer& buffer,
        const count_handler& handler) NOEXCEPT;
    void async_read_some(const io::mutable_buffer& buffer,
        const count_handler& handler) NOEXCEPT;
    void async_write(const io::const_buffer& buffer, bool binary,
        bool finish, const count_handler& handler) NOEXCEPT;
    void transmit(const std::span<const io::const_buffer>& buffers,
        bool hold, const count_handler& handler) NOEXCEPT;
    void interject(const std::span<const io::const_buffer>& buffers,
        const count_handler& handler) NOEXCEPT;
    void async_read_http(http::flat_buffer& buffer, http::request& request,
        const count_handler& handler) NOEXCEPT;
    void async_write_http(http::response&& response, bool head,
        const count_handler& handler) NOEXCEPT;

private:
    struct peer_state
    {
        typedef std::shared_ptr<peer_state> ptr;

        peer_state(messages::peer::frame& value,
            system::data_chunk& payload) NOEXCEPT
          : reader{ value, payload }, payload{ payload }
        {
        }

        messages::peer::body::reader reader;
        system::data_chunk& payload;
        system::data_array<messages::peer::heading::size()> head{};
        bool headed{};
    };

    struct zmtp_read_state
    {
        typedef std::shared_ptr<zmtp_read_state> ptr;

        zmtp_read_state(rpc::request& request) NOEXCEPT
          : out{ request }
        {
        }

        rpc::request& out;
        zmtp::stream::frame frame{};
        parts_t parts{};
        size_t total{};
    };

    using body_parser = http::body_parser<true, http::body>;
    using body_parser_ptr = std::shared_ptr<body_parser>;
    using http_serializer = http::serializer<false, http::body>;
    using body_serializer = http::body_serializer<false, http::body>;
    using notify_serializer = http::body_serializer<true, http::body>;

    template <class Serializer>
    struct serialize_state
    {
        typedef std::shared_ptr<serialize_state> ptr;
        using message_type = typename Serializer::message_type;

        serialize_state(message_type&& message) NOEXCEPT
          : value{ std::move(message) }, serializer{ value }
        {
        }

        message_type value;
        Serializer serializer;
        http::const_buffers buffers{};
    };

    struct header_state
    {
        typedef std::shared_ptr<header_state> ptr;

        header_state(std::string&& text) NOEXCEPT
          : header{ std::move(text) }
        {
        }

        std::string header;
    };

    struct chunk_state
    {
        typedef std::shared_ptr<chunk_state> ptr;
        using out_buffer = http::body::writer::out_buffer;

        chunk_state(http::response&& response) NOEXCEPT
          : value{ std::move(response) }, writer{ value.base(), value.body() }
        {
        }

        // The part that closes its batch terminates the chunked body.
        inline bool last() const NOEXCEPT
        {
            const auto& body = value.body();
            return body.contains<rpc::response>() &&
                rpc::closes_batch(body.get<rpc::response>());
        }

        bool more{ true };
        http::response value;
        http::body::writer writer;
        std::string prefix{};
        http::const_buffers buffers{};
    };

    struct ws_frame
    {
        typedef std::shared_ptr<ws_frame> ptr;

        system::data_chunk header{};
        system::data_chunk payload{};
        io::const_buffer data{};
        count_handler handler{};
        std::array<io::const_buffer, two> buffers{};
        bool control{};
        bool finish{};
    };

    enum class parse_mode
    {
        header,
        some,
        all
    };

    // do
    // ------------------------------------------------------------------------

    // stop
    void do_stop() NOEXCEPT;
    void do_lazy_stop() NOEXCEPT;
    void do_ws_stop() NOEXCEPT;
    void do_tls_stop() NOEXCEPT;
    void do_linger() NOEXCEPT;
    void do_drain(const system::chunk_ptr& sink) NOEXCEPT;

    // config
    void do_ws_event(ws::opcode kind,
        const system::data_chunk& data) NOEXCEPT;

    // wait
    void do_watch(const result_handler& handler) NOEXCEPT;
    void do_poll(const result_handler& handler) NOEXCEPT;

    // connection
    void do_connect(const io::endpoints& range,
        const result_handler& handler) NOEXCEPT;
    void do_connect_one(const io::endpoints& range, size_t index,
        const result_handler& handler) NOEXCEPT;
    void do_handshake(const result_handler& handler) NOEXCEPT;
    void do_upgrade(const result_handler& handler) NOEXCEPT;

    // ws (framed)
    void do_ws_read(ref<http::flat_buffer> out,
        const count_handler& handler) NOEXCEPT;
    void do_ws_write(const io::const_buffer& in, bool binary,
        const count_handler& handler) NOEXCEPT;
    void do_ws_read_message(const ref<http::flat_buffer>& out,
        const count_handler& handler) NOEXCEPT;
    void ws_send_data(const io::const_buffer& data, bool binary,
        bool finish, const count_handler& handler) NOEXCEPT;
    void ws_send(ws::opcode code, const system::data_chunk& payload,
        const count_handler& handler) NOEXCEPT;
    void ws_pong(const system::data_chunk& payload) NOEXCEPT;
    void ws_write_next() NOEXCEPT;

    // tcp (fixed)
    void do_tcp_read(const io::mutable_buffer& out,
        const count_handler& handler) NOEXCEPT;

    // udp (datagram)
    void do_udp_read(const io::mutable_buffer& out,
        const count_handler& handler) NOEXCEPT;
    void do_udp_write(const io::const_buffer& in,
        const count_handler& handler) NOEXCEPT;

    // rpc (transport selection)
    void do_rpc_read(const ref<http::flat_buffer>& buffer,
        const ref<rpc::request>& request,
        const count_handler& handler) NOEXCEPT;
    void do_rpc_write(const rpc::response_ptr& response,
        const count_handler& handler) NOEXCEPT;
    void do_rpc_notify(const rpc::request_ptr& notification,
        const count_handler& handler) NOEXCEPT;

    // zmtp (rpc by role)
    void do_zmtp_read(const zmtp_read_state::ptr& in,
        const count_handler& handler) NOEXCEPT;
    void do_zmtp_notify(const rpc::request_ptr& out,
        const count_handler& handler) NOEXCEPT;
    void do_zmtp_response(const rpc::response_ptr& out,
        const count_handler& handler) NOEXCEPT;
    void do_zmtp_write(const zmtp_write_state::ptr& packet,
        const count_handler& handler) NOEXCEPT;

    // peer
    void do_peer_read(size_t total, const peer_state::ptr& in,
        const count_handler& handler) NOEXCEPT;
    void do_peer_write(const messages::peer::frame_ptr& out,
        const count_handler& handler) NOEXCEPT;

    // body
    template <class Serializer>
    void body_send(typename Serializer::message_type&& message,
        count_handler&& handler) NOEXCEPT;

    // detect (first read)
    void do_detect(const ref<http::flat_buffer>& buffer, bool binary,
        const count_handler& handler) NOEXCEPT;

    // http
    void do_http_read(ref<http::flat_buffer> buffer,
        const ref<http::request>& request,
        const count_handler& handler) NOEXCEPT;
    void do_http_write(const http::response_ptr& response, bool head,
        const count_handler& handler) NOEXCEPT;

    // codec
    template <class Parser>
    void do_parse(const ref<http::flat_buffer>& buffer,
        const std::shared_ptr<Parser>& parser, parse_mode mode, size_t total,
        const count_handler& handler) NOEXCEPT;
    template <class Serializer>
    void do_serialize(const std::shared_ptr<serialize_state<Serializer>>& out,
        size_t total, const count_handler& handler) NOEXCEPT;

    // http (progressive)
    void do_http_read_header(ref<http::flat_buffer> buffer,
        const http_parser_ptr& parser, const count_handler& handler) NOEXCEPT;
    void do_http_read_body(ref<http::flat_buffer> buffer,
        const http_parser_ptr& parser, parse_mode mode,
        const count_handler& handler) NOEXCEPT;
    void do_http_write_header(const header_state::ptr& out,
        const count_handler& handler) NOEXCEPT;
    void do_chunk_write(code ec, size_t total,
        const chunk_state::ptr& out, const count_handler& handler) NOEXCEPT;

    // handle
    // ------------------------------------------------------------------------

    // stop (lazy)
    void handle_lazy_timer(const code& ec) NOEXCEPT;
    void handle_ws_close(const code& ec) NOEXCEPT;
    void handle_tls_close(const code& ec) NOEXCEPT;
    void handle_drain(const code& ec,
        const system::chunk_ptr& sink) NOEXCEPT;

    // ws (framed)
    void handle_ws_read_message(const code& ec, size_t size,
        const ref<http::flat_buffer>& out,
        const count_handler& handler) NOEXCEPT;
    void handle_ws_frame(const code& ec, size_t size,
        const ws_frame::ptr& frame) NOEXCEPT;
    void handle_ws_echo(const code& ec, size_t size,
        const ref<http::flat_buffer>& out,
        const count_handler& handler) NOEXCEPT;
    void handle_accept_websocket(const code& ec, size_t size,
        const system::chunk_ptr& out, const ref<http::flat_buffer>& buffer,
        bool accepted, const result_handler& handler) NOEXCEPT;

    // wait
    void handle_watch(const code& ec,
        const result_handler& handler) NOEXCEPT;
    void handle_poll(const code& ec,
        const result_handler& handler) NOEXCEPT;


    // connect/accept
    void handle_accept(code ec,
        const result_handler& handler) NOEXCEPT;
    void handle_connect(const code& ec, const io::endpoint& peer,
        const result_handler& handler) NOEXCEPT;
    void handle_connect_one(const code& ec,
        const io::endpoints& range, size_t next, const io::endpoint& peer,
        const result_handler& handler) NOEXCEPT;
    void handle_handshake(const code& ec,
        const result_handler& handler) NOEXCEPT;
    void handle_handshaked(const code& ec,
        const result_handler& handler) NOEXCEPT;
    void handle_handshake_timer(const code& ec) NOEXCEPT;
    void handle_encrypted_handshake(const code& ec,
        const result_handler& handler) NOEXCEPT;
    void handle_publisher_handshake(const code& ec,
        const result_handler& handler) NOEXCEPT;
    void handle_detection(const code& ec,
        const result_handler& handler) NOEXCEPT;
    void handle_secure_detection(const code& ec,
        const result_handler& handler) NOEXCEPT;

    // read/write (tcp/ws)
    void handle_async(const code& ec, size_t size,
        const count_handler& handler,const std::string& operation) NOEXCEPT;

    // peer
    void handle_peer_read(const code& ec, size_t size, size_t residue,
        size_t total, const peer_state::ptr& in,
        const count_handler& handler) NOEXCEPT;
    void handle_peer_read_encrypted(const code& ec, uint8_t identifier,
        const std::string& command, const std::span<const uint8_t>& payload,
        const peer_state::ptr& in, const count_handler& handler) NOEXCEPT;


    // rpc
    void handle_rpc_read(const code& ec, size_t bytes,
        const ref<rpc::request>& out, const http::request_ptr& in,
        const count_handler& handler) NOEXCEPT;

    // zmtp
    void handle_zmtp_read(const code& ec, size_t size,
        const zmtp_read_state::ptr& in, const count_handler& handler) NOEXCEPT;

    // body
    void handle_body_read(const code& ec, size_t size,
        const count_handler& handler) NOEXCEPT;

    // detect
    void handle_detect(const code& ec, size_t size,
        const ref<http::flat_buffer>& buffer, bool binary,
        const count_handler& handler) NOEXCEPT;

    // http/ws (native/rpc)
    void handle_http_read(const code& ec, size_t size,
        const ref<http::request>& request, const http_parser_ptr& parser,
        const count_handler& handler) NOEXCEPT;
    void handle_http_write(const code& ec, size_t size,
        const count_handler& handler) NOEXCEPT;

    // codec
    template <class Parser>
    void handle_parse(const code& ec, size_t size,
        const ref<http::flat_buffer>& buffer,
        const std::shared_ptr<Parser>& parser, parse_mode mode, size_t total,
        const count_handler& handler) NOEXCEPT;
    template <class Serializer>
    void handle_serialize(const code& ec, size_t size,
        const std::shared_ptr<serialize_state<Serializer>>& out, size_t total,
        const count_handler& handler) NOEXCEPT;

    // http (progressive)
    void handle_http_read_header(const code& ec, size_t size,
        const http_parser_ptr& parser, const count_handler& handler) NOEXCEPT;
    void handle_http_write_header(const code& ec, size_t size,
        const header_state::ptr& out, const count_handler& handler) NOEXCEPT;
    void handle_chunk_write(const code& ec, size_t size, size_t total,
        const chunk_state::ptr& out, const count_handler& handler) NOEXCEPT;
    void handle_chunk_last(const code& ec, size_t size, size_t total,
        const count_handler& handler) NOEXCEPT;

    // buffer
    void assign_buffer(http::body::value_type& body) NOEXCEPT;
    void reclaim_buffer() NOEXCEPT;

    // transport
    void handle_transmit(const code& ec, size_t size, size_t held,
        const count_handler& handler) NOEXCEPT;

    // utility
    // ------------------------------------------------------------------------

    void logx(const std::string& context, const code& ec) const NOEXCEPT;
    size_t next_one(const io::endpoints& range,
        size_t index) const NOEXCEPT;

protected:
    // These are thread safe.
    const bool inbound_;
    const bool proxied_;
    const size_t maximum_;
    const size_t header_;
    const size_t minimum_buffer_;
    const io::endpoint bind_;
    const size_t slot_;
    io::strand strand_;
    io::context& service_;
    const context context_;
    const zmtp::role role_;
    std::atomic_bool lazy_{};
    std::atomic_bool stopped_{};
    std::atomic_bool websocket_{};
    std::atomic_bool detected_{};
    std::atomic_bool downgraded_{};

    // These are protected by strand (see also handle_accept).
    config::address address_;
    config::endpoint endpoint_;
    config::endpoint binding_;
    deadline::ptr timer_;
    deadline::ptr watch_;
    socket_t socket_;
    bool handshaked_{};

    // Retains the detection prefix for a v1 peer (see handle_detection).
    http::flat_buffer detection_{ p2ps::stream::detection_size };

    // Retains serialization buffer (allocated on first write), readable bytes
    // of which are held writes.
    http::flat_buffer response_;
    std::function<void()> deferred_{};
    std::function<void()> settled_{};
    bool hold_{};
    bool settling_{};
    bool sending_{};

    // Websocket framing (once upgraded).
    std::optional<ws::reader> ws_reader_{};
    http::flat_buffer ws_input_{};
    std::deque<ws_frame::ptr> ws_queue_{};
    ws_frame::ptr ws_pong_{};
    bool ws_writing_{};
    bool ws_continuing_{};
    bool ws_closing_{};
};

typedef std::function<void(const code&, const socket::ptr&)> socket_handler;

// Should not be noexcept.
#define VARIANT_DISPATCH_METHOD(object, method) \
std::visit([&](auto&& value) \
{ \
    value.get().method; \
}, object)

// Should not be noexcept.
#define VARIANT_DISPATCH_FUNCTION(function, object, ...) \
std::visit([&](auto&& value) \
{ \
    function(value.get(), __VA_ARGS__); \
}, object)

} // namespace network
} // namespace libbitcoin

#endif
