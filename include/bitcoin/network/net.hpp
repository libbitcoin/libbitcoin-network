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
#ifndef LIBBITCOIN_NETWORK_NET_HPP
#define LIBBITCOIN_NETWORK_NET_HPP

#include <atomic>
#include <unordered_set>
#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/channels/channels.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/net/net.hpp>
#include <bitcoin/network/sessions/sessions.hpp>
#include <bitcoin/network/settings.hpp>

namespace libbitcoin {
namespace network {

/// TODO: rename to net.h/cpp, net_peer.cpp, net_client.cpp (not derived).
/// Peer-to-Peer network class, virtual, thread safe with exceptions:
/// * attach must be called from network strand.
/// * close must not be called concurrently or from any threadpool thread.
class BCT_API net
  : public reporter
{
public:
    typedef std::shared_ptr<net> ptr;

    typedef uint64_t object_key;

    typedef desubscriber<object_key> stop_subscriber;
    typedef stop_subscriber::handler stop_handler;
    typedef stop_subscriber::completer stop_completer;

    typedef desubscriber<object_key, const channel::ptr&> channel_subscriber;
    typedef channel_subscriber::handler channel_notifier;
    typedef channel_subscriber::completer channel_completer;

    typedef rpc::broadcaster<rpc::interface::peer::broadcast> broadcaster;

    /// Identifiers of active peer channels.
    typedef std::vector<uint64_t> channel_ids;

    /// Totals of closed peer channels, with the active identifiers.
    struct totals
    {
        typedef std::shared_ptr<const totals> cptr;
        typedef std::function<void(const code&, const cptr&)> handler;

        using counters = messages::peer::registry::counters_t;

        uint64_t sent{};
        uint64_t received{};
        channel_ids actives{};
        counters bytes_sent_by_message{};
        counters bytes_received_by_message{};
        counters messages_sent_by_message{};
        counters messages_received_by_message{};
    };
    
    /// Constructors.
    /// -----------------------------------------------------------------------

    DELETE_COPY_MOVE(net);

    /// Construct an instance from config.
    net(const configuration& config, const logger& log,
        uint64_t required_services=messages::peer::service::node_none,
        uint64_t provided_services=messages::peer::service::node_none) NOEXCEPT;

    /// Construct an instance from settings (deprecated).
    net(const settings& settings, const logger& log,
        uint64_t required_services=messages::peer::service::node_none,
        uint64_t provided_services=messages::peer::service::node_none) NOEXCEPT;

    /// Calls close().
    virtual ~net() NOEXCEPT;

    /// Broadcasts.
    /// -----------------------------------------------------------------------

    /// Broadcast a message to subscribed channels, sender identifies source.
    template <class Message>
    void broadcast(const typename Message::cptr& message,
        object_key sender) NOEXCEPT
    {
        io::post(strand_,
            std::bind(&net::do_broadcast<Message>, this, message, sender));
    }

    /// Count a channel demand for wire tx|block broadcasts (or uncount).
    virtual void demand_wire_tx(bool demand) NOEXCEPT;
    virtual void demand_wire_block(bool demand) NOEXCEPT;

    /// Some channel demands wire tx|block broadcasts.
    virtual bool wire_tx_demanded() const NOEXCEPT;
    virtual bool wire_block_demanded() const NOEXCEPT;

    /// Sequences.
    /// -----------------------------------------------------------------------

    /// Invoke startup and seeding sequence, not thread safe or restartable.
    virtual void start(result_handler&& handler) NOEXCEPT;

    /// Run inbound and outbound sessions, call from start result handler.
    virtual void run(result_handler&& handler) NOEXCEPT;

    /// Idempotent call to block on work stop.
    /// Must not call concurrently or from any threadpool thread (see ~).
    virtual void close() NOEXCEPT;

    /// The node threadpool is stopped and may still be joining.
    virtual bool closed() const NOEXCEPT;

    /// Suspensions.
    /// -----------------------------------------------------------------------
    /// Service connections are managed independently from P2P.

    /// P2P connections are suspended (incoming and/or outgoing).
    virtual bool suspended() const NOEXCEPT;

    /// Suspend all P2P connections.
    virtual void suspend(const code& ec) NOEXCEPT;

    /// Resume all P2P connection.
    virtual bool resume() NOEXCEPT;

    /// Stop sessions attached as services (not resumable).
    virtual void stop_services(const code& ec) NOEXCEPT;

    /// Properties.
    /// -----------------------------------------------------------------------

    /// Network configuration settings.
    const settings& network_settings() const NOEXCEPT;

    /// Return a reference to the network io_context (thread safe).
    io::context& service() NOEXCEPT;

    /// Return a reference to the network strand (thread safe).
    io::strand& strand() NOEXCEPT;

    /// The strand is running in this thread.
    bool stranded() const NOEXCEPT;

    /// Subscriptions.
    /// -----------------------------------------------------------------------
    /// Channel pointer should only be retained when subscribed to its stop, and
    /// must be unretained in stop handler invoke, otherwise it will leak.
    /// To subscribe to disconnections, subscribe to each channel stop.
    /// Subscriptions and unsubscriptions are allowed before start.

    /// Subscribe to connection creation.
    /// Call after close invokes handlers with error::subscriber_stopped.
    virtual void subscribe_connect(channel_notifier&& handler,
        channel_completer&& complete) NOEXCEPT;

    /// Subscribe to service stop.
    /// Call after close invokes handlers with error::subscriber_stopped.
    virtual void subscribe_close(stop_handler&& handler,
        stop_completer&& complete) NOEXCEPT;

    /// Unsubscribe by subscription key, error::desubscribed passed to handler.
    virtual void unsubscribe_connect(object_key key) NOEXCEPT;
    virtual void unsubscribe_close(object_key key) NOEXCEPT;

    /// P2P Manual connections.
    /// -----------------------------------------------------------------------

    /// Maintain a connection.
    virtual void connect(const config::endpoint& endpoint) NOEXCEPT;

    /// Maintain a connection, callback is invoked on each try.
    virtual void connect(const config::endpoint& endpoint,
        channel_notifier&& handler) NOEXCEPT;

    /// P2P Administration.
    /// -----------------------------------------------------------------------

    /// Get a randomized subset of pooled addresses.
    virtual void dump_addresses(address_handler&& handler) NOEXCEPT;

    /// Service Properties.
    /// -----------------------------------------------------------------------

    /// Set the number of connected channels of the service (thread safe).
    virtual void set_connections(uint8_t service, size_t count) NOEXCEPT;

    /// P2P Properties.
    /// -----------------------------------------------------------------------

    /// Get the number of addresses.
    virtual size_t address_count() const NOEXCEPT;

    /// Get the number of addresses by address type.
    virtual config::address_counts address_counts() const NOEXCEPT;

    /// Get the number of address reservations.
    virtual size_t reserved_count() const NOEXCEPT;

    /// Get the closed channel byte totals with the active channel identifiers.
    virtual void fetch_totals(totals::handler&& handler) NOEXCEPT;

    /// Get the number of channels.
    virtual size_t channel_count() const NOEXCEPT;

    /// Get the number of inbound channels.
    virtual size_t inbound_channel_count() const NOEXCEPT;

    /// Operators.
    /// -----------------------------------------------------------------------

    /// This avoids undefine type warning in forward session usage.
    operator const logger&() const NOEXCEPT
    {
        return log;
    }

    /// TEMP HACKS.
    /// -----------------------------------------------------------------------
    /// Not thread safe, read from stranded handler only.

    virtual size_t stop_subscriber_count() const NOEXCEPT
    {
        return stop_subscriber_.size();
    }

    virtual size_t service_subscriber_count() const NOEXCEPT
    {
        return service_subscriber_.size();
    }

    virtual size_t connect_subscriber_count() const NOEXCEPT
    {
        return connect_subscriber_.size();
    }

    virtual size_t nonces_count() const NOEXCEPT
    {
        return nonces_.size();
    }

protected:
    /// Attach session until close, caller must start (requires strand).
    template <class Session, class Network, typename... Args>
    typename Session::ptr attach(Network& net, Args&&... args) NOEXCEPT
    {
        BC_ASSERT_MSG(stranded(), "subscribe_close");
        const auto id = create_key();
        const auto session = create_session<Session>(net, id,
            std::forward<Args>(args)...);

        // Session lifetime is ensured by the network stop subscriber.
        subscribe_close([=](const code&) NOEXCEPT
        {
            session->stop();
            return false;
        }, id);

        return session;
    }

    /// Attach session until stop_services or close, caller must start
    /// (requires strand).
    template <class Session, class Network, typename... Args>
    typename Session::ptr attach_service(Network& net, Args&&... args) NOEXCEPT
    {
        BC_ASSERT_MSG(stranded(), "subscribe_service");
        const auto id = create_key();
        const auto session = create_session<Session>(net, id,
            std::forward<Args>(args)...);

        // If services are already stopped, the stop must follow caller start.
        subscribe_service([=, this](const code& ec) NOEXCEPT
        {
            if (ec == error::subscriber_stopped)
                io::post(strand_, [=]() NOEXCEPT { session->stop(); });
            else
                session->stop();

            return false;
        }, id);

        return session;
    }

    /// Base session (no derived session access).
    /// -----------------------------------------------------------------------
    friend class session;

    /// I/O factories.
    virtual acceptor::ptr create_service(socket::parameters&& params) NOEXCEPT;
    virtual connector::ptr create_service_connector(
        socket::parameters&& params) NOEXCEPT;
    virtual acceptor::ptr create_acceptor(
        const socket::context& context={}) NOEXCEPT;
    virtual acceptor_sam::ptr create_acceptor_sam() NOEXCEPT;
    virtual connector::ptr create_seed_connector(size_t slot) NOEXCEPT;
    virtual connector::ptr create_manual_connector(size_t slot) NOEXCEPT;
    virtual connectors_ptr create_connectors(size_t count,
        size_t slot) NOEXCEPT;
    virtual connector::ptr create_connector(const settings::socks5& socks,
        const settings::tcp_server& options, size_t slot) NOEXCEPT;
    virtual connector::ptr to_connector(const settings::socks5& socks,
        const settings::tcp_server& options,
        const socket::parameters::duration& connect_timeout,
        size_t slot) NOEXCEPT;

    /// Sequences.
    virtual void do_start(const result_handler& handler) NOEXCEPT;
    virtual void do_run(const result_handler& handler) NOEXCEPT;
    virtual void do_close() NOEXCEPT;

    /// Notify subscribers of new non-seed connection, require strand.
    virtual void notify_connect(const channel::ptr& channel) NOEXCEPT;
    virtual void subscribe_close(stop_handler&& handler) NOEXCEPT;
    virtual object_key create_key() NOEXCEPT;

    /// Base P2P session (no concrete P2P session access).
    /// -----------------------------------------------------------------------
    friend class session_peer;

    /// P2P hosts collection.
    virtual void take(hosts::family family,
        address_item_handler&& handler) NOEXCEPT;
    virtual void restore(const address_item_cptr& address,
        result_handler&& complete) NOEXCEPT;
    virtual void fetch(address_handler&& handler) NOEXCEPT;
    virtual void save(const address_cptr& message,
        count_handler&& complete) NOEXCEPT;
    virtual void seed() NOEXCEPT;

    /// P2P loopback detection.
    virtual bool store_nonce(const channel_peer& channel) NOEXCEPT;
    virtual bool unstore_nonce(const channel_peer& channel) NOEXCEPT;
    virtual bool is_loopback(const channel_peer& channel) const NOEXCEPT;

    /// P2P channel counting with address deconfliction.
    virtual code count_channel(const channel_peer& channel) NOEXCEPT;
    virtual void uncount_channel(const channel_peer& channel) NOEXCEPT;

    /// P2P attach sessions (override to customize), require strand.
    virtual session_seed::ptr attach_seed_session() NOEXCEPT;
    virtual session_manual::ptr attach_manual_session() NOEXCEPT;
    virtual session_inbound::ptr attach_inbound_session() NOEXCEPT;
    virtual session_outbound::ptr attach_outbound_session() NOEXCEPT;

private:
    // Sessions are attached after network start.
    template <class Session, class Network, typename... Args>
    typename Session::ptr create_session(Network& net, object_key id,
        Args&&... args) NOEXCEPT
    {
        BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
        return std::make_shared<Session>(net, id, std::forward<Args>(args)...);
        BC_POP_WARNING()
    }

    // Broadcasts.
    template <class Message>
    void do_broadcast(const typename Message::cptr& message,
        object_key sender) NOEXCEPT
    {
        BC_ASSERT(stranded());

        using namespace rpc;
        broadcaster_.notify(request_t
        {
            .method = Message::command,
            .params = { array_t{ any_t{ message }, { sender } } }
        });
    }

    // Suspensions.
    void suspend_services() NOEXCEPT;
    void resume_services() NOEXCEPT;
    void suspend_acceptors() NOEXCEPT;
    void resume_acceptors() NOEXCEPT;
    void suspend_connectors() NOEXCEPT;
    void resume_connectors() NOEXCEPT;

    // Sequences.
    void handle_start(const code& ec, const result_handler& handler) NOEXCEPT;
    void handle_run(const code& ec, const result_handler& handler) NOEXCEPT;

    // Subscriptions.

    void do_unsubscribe_connect(object_key key) NOEXCEPT;
    void do_notify_connect(const channel::ptr& channel) NOEXCEPT;
    void do_subscribe_connect(const channel_notifier& handler,
        const channel_completer& complete) NOEXCEPT;

    code subscribe_close(stop_handler&& handler, object_key key) NOEXCEPT;
    void do_unsubscribe_close(object_key key) NOEXCEPT;
    void do_subscribe_close(const stop_handler& handler,
        const stop_completer& complete) NOEXCEPT;

    code subscribe_service(stop_handler&& handler, object_key key) NOEXCEPT;
    void do_stop_services(const code& ec) NOEXCEPT;

    // P2P
    // ------------------------------------------------------------------------

    // P2P manual connections.
    void do_connect(const config::endpoint& endpoint) NOEXCEPT;
    void do_connect_handled(const config::endpoint& endpoint,
        const channel_notifier& handler) NOEXCEPT;

    // P2P hosts collection.

    virtual code start_hosts() NOEXCEPT;
    virtual code stop_hosts() NOEXCEPT;

    void do_take(hosts::family family,
        const address_item_handler& handler) NOEXCEPT;
    void do_restore(const address_item_cptr& address,
        const result_handler& handler) NOEXCEPT;
    void do_fetch(const address_handler& handler) NOEXCEPT;
    void do_save(const address_cptr& message,
        const count_handler& handler) NOEXCEPT;
    void do_seed() NOEXCEPT;

    // P2P diagnostic accumulators.    
    void do_fetch_totals(const totals::handler& handler) NOEXCEPT;

    // These are thread safe.
    const settings& settings_;
    const bool privacy_;
    std::atomic_bool closed_{ false };
    std::atomic_bool accept_suspended_{ false };
    std::atomic_bool service_suspended_{ false };
    std::atomic_bool connect_suspended_{ false };
    std::atomic<size_t> inbound_channel_count_{};
    std::atomic<size_t> total_channel_count_{};
    std::atomic<uint64_t> peer_received_{};
    std::atomic<uint64_t> peer_sent_{};
    std::atomic<size_t> wire_tx_demand_{};
    std::atomic<size_t> wire_block_demand_{};

    // These are protected by strand.
    session_manual::ptr manual_{};
    session_seed::ptr seed_{};
    threadpool threadpool_;

    // This is thread safe.
    io::strand strand_;

    // These are protected by strand.
    hosts hosts_;
    object_key keys_{};
    channel_ids actives_{};
    totals::counters bytes_sent_by_message_{};
    totals::counters bytes_received_by_message_{};
    totals::counters messages_sent_by_message_{};
    totals::counters messages_received_by_message_{};
    broadcaster broadcaster_{};
    stop_subscriber stop_subscriber_{};
    stop_subscriber service_subscriber_{};
    channel_subscriber connect_subscriber_{};
    std::unordered_set<uint64_t> nonces_{};
};

} // namespace network
} // namespace libbitcoin

#endif
