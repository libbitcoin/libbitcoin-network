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
#ifndef LIBBITCOIN_NETWORK_SETTINGS_HPP
#define LIBBITCOIN_NETWORK_SETTINGS_HPP

#include <filesystem>
#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/messages/messages.hpp>
#include <bitcoin/network/noise/noise.hpp>
#include <bitcoin/network/p2ps/p2ps.hpp>
#include <bitcoin/network/tls/tls.hpp>
#include <bitcoin/network/zmtp/zmtp.hpp>

#define BC_HTTP_SERVER_NAME "libbitcoin/4"
#define BC_USER_AGENT "/libbitcoin:" LIBBITCOIN_NETWORK_VERSION "/"

namespace libbitcoin {
namespace network {

constexpr auto kilobyte = system::power2<uint32_t>(10u);
constexpr auto megabyte = system::power2<uint32_t>(20u);
constexpr auto max_payload = system::possible_narrow_cast<uint32_t>(
    messages::peer::max_payload);

/// Common network configuration settings, properties not thread safe.
struct BCT_API settings
{
    /// Tls and noise contexts, either applied by detection of accepted socket.
    struct tls_noise
    {
        ref<const tls::context> tls_context;
        ref<const noise::context> noise_context;
    };

    /// Udp (datagram) transport, connected only (not proxied, no tls).
    struct udp
    {
    };

    /// The transport of a socket is selected by its context (none is clear).
    using transport = std::variant
    <
        std::monostate,
        ref<const tls::context>,
        ref<const p2ps::context>,
        ref<const zmtp::context>,
        ref<const noise::context>,
        tls_noise,
        udp
    >;

    struct BCT_API socks5
    {
        DEFAULT_COPY_MOVE_DESTRUCT(socks5);
        socks5() NOEXCEPT;

        /// Proxy credentials are stored and passed in cleartext.
        std::string username{};
        std::string password{};

        /// Socks5 proxy (default port convention is 1080, but not defaulted).
        config::endpoint socks{};

        /// True if socks::port is non-zero.
        virtual bool proxied() const NOEXCEPT;

        /// False if both username and password are empty.
        virtual bool authenticated() const NOEXCEPT;
    };

    struct BCT_API sam
    {
        DEFAULT_COPY_MOVE_DESTRUCT(sam);
        sam() NOEXCEPT;

        /// Read the key and derive the self address (const after initialize).
        virtual code initialize() NOEXCEPT;

        /// The address of a destination private key (base64), or unspecified.
        static config::address to_self(const std::string& key) NOEXCEPT;

        /// Bridge credentials are stored and passed in cleartext.
        std::string username{};
        std::string password{};

        /// I2P sam bridge (default port convention is 7656, but not defaulted).
        config::endpoint bridge{};

        /// Destination private key file (base64), created if not existing.
        system::config::path key_path{};

        /// The stored destination key, empty if unconfigured or not existing.
        std::string key{};

        /// The address of the stored key, unspecified if there is no key.
        config::address self{};

        /// True if bridge::port is non-zero.
        virtual bool bridged() const NOEXCEPT;

        /// False if both username and password are empty.
        virtual bool authenticated() const NOEXCEPT;
    };

    struct BCT_API tcp_server
    {
        DEFAULT_COPY_MOVE_DESTRUCT(tcp_server);
        tcp_server(const std::string_view& logging_name) NOEXCEPT;

        /// For logging only.
        std::string name;

        config::authorities binds{};
        uint16_t bind_port{ 0 };
        uint16_t connections{ 0 };
        uint16_t address_connections{ 0 };
        uint32_t inactivity_minutes{ 10 };
        uint32_t expiration_minutes{ 60 };
        uint32_t minimum_buffer{ 4 * kilobyte };
        uint32_t minimum_response{ 4 * kilobyte };
        uint32_t maximum_buffer{ 64 * kilobyte };
        uint32_t maximum_request{ max_payload };
        uint32_t maximum_backlog{ megabyte };
        uint32_t connect_timeout_seconds{ 0 };
        uint32_t rate_limit{ 0 };

        /// Helpers.
        virtual bool enabled() const NOEXCEPT;
        virtual steady_clock::duration inactivity() const NOEXCEPT;
        virtual steady_clock::duration expiration() const NOEXCEPT;

        /// The outbound binding of the slot, unspecified if no binds.
        virtual io::endpoint binding(size_t slot) const NOEXCEPT;

        /// Set the default port of bindings that do not specify a port.
        virtual void default_ports() NOEXCEPT;

        /// Set the minimum response buffer to the minimum (request) buffer.
        virtual void default_buffers() NOEXCEPT;
    };

    struct BCT_API udp_server
      : public tcp_server
    {
        DEFAULT_COPY_MOVE_DESTRUCT(udp_server);
        udp_server(const std::string_view& logging_name) NOEXCEPT;

        /// The client endpoints sent to, each connected from start to stop.
        config::endpoints clients{};

        /// Helpers.
        bool enabled() const NOEXCEPT override;
    };

    struct BCT_API secure_server
      : public tcp_server
    {
        DEFAULT_COPY_MOVE_DESTRUCT(secure_server);
        secure_server(const std::string_view& logging_name) NOEXCEPT;

        /// Initialize the secure context (required before use).
        virtual code initialize_context() NOEXCEPT;

        /// Secured bindings.
        config::authorities safes{};
        uint16_t safe_port{ 0 };

        /// Set the default port of bindings that do not specify a port.
        void default_ports() NOEXCEPT override;

        /// The secured bindings are configured (default false).
        virtual bool secure() const NOEXCEPT;

        /// Requires client authentication (default false).
        virtual bool authenticate() const NOEXCEPT;

        /// The socket context applied to the clear bindings (default none).
        virtual transport clear_context() const NOEXCEPT;

        /// The socket context applied to the secured bindings (default none).
        virtual transport secure_context() const NOEXCEPT;
    };

    struct BCT_API tls_server
      : public secure_server
    {
        DELETE_COPY(tls_server);
        tls_server(const std::string_view& logging_name) NOEXCEPT;

        /// Initialize the tls::context (required before use).
        code initialize_context() NOEXCEPT override;

        /// Server private key decryption password (optional).
        std::string key_pass{};

        /// Path to server private key file (PEM).
        system::config::path key_path{};

        /// Path to server certificate file (PEM).
        system::config::path cert_path{};

        /// Directory for CA certificates for client authentication (optional).
        system::config::path cert_auth{};

        /// Thread safe socket tls context (const after initialize).
        std::unique_ptr<tls::context> context{};

        /// The secured bindings are served by tls (default true).
        virtual bool tls_secured() const NOEXCEPT;

        /// False if safes, certificate_path, or key_path is empty.
        bool secure() const NOEXCEPT override;

        /// Requires client authentication (certificate authority specified).
        bool authenticate() const NOEXCEPT override;

        /// The tls::context (initialized).
        transport secure_context() const NOEXCEPT override;
    };

    struct BCT_API zmtp_server
      : public secure_server
    {
        DELETE_COPY(zmtp_server);
        zmtp_server(const std::string_view& logging_name) NOEXCEPT;

        /// Initialize CURVE context (invalid_configuration if key or client
        /// certificate is malformed, as downgrade would be silent).
        code initialize_context() NOEXCEPT override;

        /// The CurveZMQ server secret key (Z85) of the secured bindings.
        system::config::base85 key{};

        /// The CurveZMQ client certificates (Z85 public keys) authorized.
        std::vector<system::config::base85> certs{};

        /// Thread safe socket zmtp contexts (const after initialize).
        const zmtp::context clear{};
        std::unique_ptr<zmtp::context> context{};

        /// False if safes or key is empty.
        bool secure() const NOEXCEPT override;

        /// Requires client authentication (client certificates specified).
        bool authenticate() const NOEXCEPT override;

        /// The NULL mechanism context.
        transport clear_context() const NOEXCEPT override;

        /// The CURVE mechanism context (initialized).
        transport secure_context() const NOEXCEPT override;
    };

    struct BCT_API http_server
      : public tls_server
    {
        using tls_server::tls_server;

        /// Initialize the tls::context and normalize hosts/origins.
        code initialize_context() NOEXCEPT override;

        /// Set the default port of bindings and advertisements without one.
        void default_ports() NOEXCEPT override;

        /// Sent via responses if configured.
        std::string server{ BC_HTTP_SERVER_NAME };

        /// Public http/https urls of the service (ws/wss on the same port).
        system::config::urls advertise{};

        /// Validated against hosts/origins if configured.
        config::endpoints hosts{};
        config::endpoints origins{};

        /// Opaque origins are always serialized as "null".
        bool allow_opaque_origin{ false };

        /// Response bodies are coded as accepted by the request.
        bool compression{ false };

        /// Basic authorization credentials stored and passed in cleartext.
        /// Not security, just compat for bitcoind on secured LAN.
        config::credentials credentials{};

        /// Seconds allowed for required authorization, zero is unlimited.
        uint32_t authorize_timeout_seconds{ 15 };

        /// Requires basic authorization.
        virtual bool authorize() const NOEXCEPT;

        /// Time allowed for required authorization, zero if unlimited.
        virtual steady_clock::duration authorize_timeout() const NOEXCEPT;

        /// True if the digest is authorized (for the method).
        virtual bool authorized(
            const system::hash_digest& digest) const NOEXCEPT;
        virtual bool permitted(const system::hash_digest& digest,
            const std::string& method) const NOEXCEPT;

        /// Normalized configured hosts/origins (initialized).
        virtual const system::string_list& host_names() const NOEXCEPT;
        virtual const system::string_list& origin_names() const NOEXCEPT;

    private:
        system::string_list host_names_{};
        system::string_list origin_names_{};
    };

    struct BCT_API websocket_server
      : public http_server
    {
        using http_server::http_server;

        // TODO: settings unique to the websocket aspect.
    };

    struct BCT_API peer_manual
      : public tcp_server, public socks5
    {
        // The friends field must be initialized after peers is set.
        peer_manual(system::chain::selection) NOEXCEPT
          : tcp_server("manual"), socks5()
        {
            maximum_backlog = 8 * megabyte;
        }

        /// Map the friends from the configured peers.
        void initialize() NOEXCEPT;

        config::endpoints peers{};
        config::addresses friends{};

        /// Request the memory pool of each manual peer once relaying (bip35).
        bool request_mempool{ false };

        /// Helpers.
        bool enabled() const NOEXCEPT override;
        virtual bool peered(
            const messages::peer::address_item& item) const NOEXCEPT;
    };

    struct BCT_API peer_outbound
      : public tcp_server, public socks5
    {
        peer_outbound(system::chain::selection context) NOEXCEPT
          : tcp_server("outbound"), socks5()
        {
            connections = 100;
            maximum_backlog = 8 * megabyte;

            // Use emplace_back due to initializer_list bug:
            // stackoverflow.com/a/20168627/1172329
            switch (context)
            {
                // TODO: from bitcoind, replace with libbitcoin seeds when up.
                case system::chain::selection::mainnet:
                {
                    seeds.reserve(9);
                    seeds.emplace_back("mainnet.libbitcoin.net", 8333_u16);
                    seeds.emplace_back("seed.bitcoin.sipa.be", 8333_u16);
                    seeds.emplace_back("dnsseed.bluematt.me", 8333_u16);
                    seeds.emplace_back("seed.bitcoin.jonasschnelli.ch",
                        8333_u16);
                    seeds.emplace_back("seed.btc.petertodd.net", 8333_u16);
                    seeds.emplace_back("seed.bitcoin.sprovoost.nl", 8333_u16);
                    seeds.emplace_back("dnsseed.emzy.de", 8333_u16);
                    seeds.emplace_back("seed.bitcoin.wiz.biz", 8333_u16);
                    seeds.emplace_back("seed.mainnet.achownodes.xyz",
                        8333_u16);
                    break;
                }
                case system::chain::selection::testnet3:
                {
                    connections = 50;
                    connect_batch_size = 10;
                    seeds.reserve(4);
                    seeds.emplace_back("testnet3.libbitcoin.net", 18333_u16);
                    seeds.emplace_back("testnet-seed.bitcoin.jonasschnelli.ch",
                        18333_u16);
                    seeds.emplace_back("seed.tbtc.petertodd.net", 18333_u16);
                    seeds.emplace_back("seed.testnet.bitcoin.sprovoost.nl",
                        18333_u16);
                    break;
                }
                case system::chain::selection::testnet4:
                {
                    connections = 50;
                    connect_batch_size = 10;
                    seeds.reserve(3);
                    seeds.emplace_back("testnet4.libbitcoin.net", 48333_u16);
                    seeds.emplace_back("seed.testnet4.bitcoin.sprovoost.nl",
                        48333_u16);
                    seeds.emplace_back("seed.testnet4.wiz.biz", 48333_u16);
                    break;
                }
                case system::chain::selection::testnet5:
                {
                    connections = 5;
                    connect_batch_size = 1;
                    seeds.reserve(1);
                    seeds.emplace_back("testnet5.libbitcoin.net", 18353_u16);
                    break;
                }
                case system::chain::selection::signet:
                {
                    seeds.reserve(3);
                    seeds.emplace_back("signet.libbitcoin.net", 38333_u16);
                    seeds.emplace_back("seed.signet.bitcoin.sprovoost.nl",
                        38333_u16);
                    seeds.emplace_back("seed.signet.achownodes.xyz", 38333_u16);
                    break;
                }
                case system::chain::selection::litecoin:
                {
                    seeds.reserve(2);
                    seeds.emplace_back("seed-a.litecoin.loshan.co.uk",
                        9333_u16);
                    seeds.emplace_back("dnsseed.thrasher.io", 9333_u16);
                    break;
                }
                case system::chain::selection::regtest:
                {
                    connections = 0;
                    host_pool_capacity = 0;
                    break;
                }
                default: break;
            }
        }

        config::endpoints seeds{};
        uint16_t connect_batch_size{ 5 };
        uint32_t host_pool_capacity{ 10000 };
        uint32_t seeding_timeout_seconds{ 30 };

        /// Helpers.
        bool enabled() const NOEXCEPT override;
        virtual size_t minimum_address_count() const NOEXCEPT;
        virtual steady_clock::duration seeding_timeout() const NOEXCEPT;
    };
    
    struct BCT_API peer_inbound
      : public tcp_server, public sam
    {
        peer_inbound(system::chain::selection context) NOEXCEPT
          : tcp_server("inbound"), sam()
        {
            connections = 200;
            maximum_backlog = 8 * megabyte;

            switch (context)
            {
                case system::chain::selection::mainnet:
                {
                    bind_port = 8333_u16;
                    break;
                }
                case system::chain::selection::testnet3:
                {
                    bind_port = 18333_u16;
                    break;
                }
                case system::chain::selection::testnet4:
                {
                    bind_port = 48333_u16;
                    break;
                }
                case system::chain::selection::testnet5:
                {
                    bind_port = 18353_u16;
                    break;
                }
                case system::chain::selection::regtest:
                {
                    bind_port = 18444_u16;
                    break;
                }
                case system::chain::selection::signet:
                {
                    bind_port = 38333_u16;
                    break;
                }
                case system::chain::selection::litecoin:
                {
                    bind_port = 9333_u16;
                    break;
                }
                default: break;
            }

            // Use emplace_back due to initializer_list bug:
            // stackoverflow.com/a/20168627/1172329
            if (is_nonzero(bind_port))
                binds.emplace_back(system::ip::address{}, bind_port);
        }

        bool enable_loopback{ false };
        config::addresses selfs{};

        /// Helpers.
        bool advertise() const NOEXCEPT;
        bool enabled() const NOEXCEPT override;
        config::address first_self() const NOEXCEPT;
    };

    DEFAULT_COPY_MOVE_DESTRUCT(settings);
    settings(system::chain::selection context) NOEXCEPT;

    /// Read files and derive values (once, before use, const thereafter).
    virtual code initialize() NOEXCEPT;

    /// The network of the defaults.
    system::chain::selection network;

    /// Bitcoin p2p sessions.
    network::settings::peer_outbound outbound;
    network::settings::peer_inbound inbound;
    network::settings::peer_manual manual;

    // [network]
    // ------------------------------------------------------------------------
    // Transport settings, common to all sessions.

    uint32_t threads{ 0 };
    uint32_t retry_timeout_seconds{ 1 };

    /// Overridden by tcp_server::connect_timeout_seconds (see connect_timeout).
    uint32_t connect_timeout_seconds{ 5 };

    /// Bytes/second allocated to each channel for sending, zero is unlimited.
    /// Send is deferred by unconsumed portion of its byte allocation, which
    /// next send of channel cannot start until it expires.
    /// Overlaps tcp_server::rate_limit (see settings::rate_limited).
    uint32_t rate_limit{ 0 };
    config::authorities blacklists{};
    config::authorities whitelists{};

    // [peer]
    // ------------------------------------------------------------------------
    // Bitcoin p2p protocol settings, common to all peer sessions.

    uint16_t address_upper{ 10 };
    uint16_t address_lower{ 5 };
    uint32_t protocol_maximum{ messages::peer::level::maximum_protocol };
    uint32_t protocol_minimum{ messages::peer::level::headers_protocol };
    uint64_t invalid_services{ 0b0001'0000'0000'0000'0000'0000'1011'0000 };
    bool enable_address{ true };
    bool enable_address_v2{ true };
    bool enable_witness_tx{ true };
    bool enable_compact{ true };
    bool enable_alert{ false };
    bool enable_reject{ false };
    bool enable_not_found{ true };
    bool enable_memory_pool{ true };
    bool enable_relay{ true };
    bool validate_checksum{ false };
    bool gossip_ipv4{ true };
    bool gossip_ipv6{ false };
    bool gossip_tor{ false };
    bool gossip_i2p{ false };
    uint32_t identifier{ 0 };
    uint32_t handshake_timeout_seconds{ 15 };
    uint32_t channel_heartbeat_minutes{ 5 };
    uint32_t maximum_skew_minutes{ 120 };
    uint32_t maximum_requests{ 500'000 };
    uint32_t request_timeout_seconds{ 60 };
    std::string user_agent{ BC_USER_AGENT };
    system::config::path path{};

    /// The bip324 (v2) peer socket context (const after initialize).
    p2ps::context peer{};

    /// Helpers.
    virtual transport peer_context() const NOEXCEPT;
    virtual size_t threads_() const NOEXCEPT;
    virtual steady_clock::duration retry_timeout() const NOEXCEPT;
    virtual steady_clock::duration channel_handshake() const NOEXCEPT;
    virtual steady_clock::duration channel_heartbeat() const NOEXCEPT;
    virtual steady_clock::duration maximum_skew() const NOEXCEPT;
    virtual steady_clock::duration request_timeout() const NOEXCEPT;
    virtual std::filesystem::path file() const NOEXCEPT;
    virtual bool gossip_v2() const NOEXCEPT;

    /// The send rate limit of a channel of the section, zero is unlimited.
    virtual uint32_t rate_limited(const tcp_server& options) const NOEXCEPT;

    /// The service connect timeout, defaulted to the network connect timeout.
    virtual steady_clock::duration connect_timeout(
        const tcp_server& options) const NOEXCEPT;

    /// Filters.
    virtual bool connectable(
        const messages::peer::address_item& item) const NOEXCEPT;
    virtual bool gossiped(
        const messages::peer::address_item& item) const NOEXCEPT;
    virtual bool unsupported(
        const messages::peer::address_item& item) const NOEXCEPT;
    virtual bool blacklisted(
        const messages::peer::address_item& item) const NOEXCEPT;
    virtual bool whitelisted(
        const messages::peer::address_item& item) const NOEXCEPT;
    virtual bool excluded(
        const messages::peer::address_item& item) const NOEXCEPT;
};

/// Network configuration, thread safe.
class BCT_API configuration
{
public:
    inline configuration(system::chain::selection context) NOEXCEPT
      : network(context)
    {
    }

    /// Settings.
    network::settings network;
};

} // namespace network
} // namespace libbitcoin

#endif
