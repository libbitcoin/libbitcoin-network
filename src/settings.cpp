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
#include <bitcoin/network/settings.hpp>

#include <filesystem>
#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/config/config.hpp>
#include <bitcoin/network/messages/messages.hpp>

namespace libbitcoin {
namespace network {

using namespace system;
using namespace messages::peer;

// Default (zero) threads is capped at this many hardware threads.
constexpr auto maximum_default_threads = 32_size;

// Prefix of each certificate in a pem file.
constexpr std::string_view certificate_prefix{ "-----BEGIN CERTIFICATE-----" };

static bool read_text(std::string& out,
    const std::filesystem::path& file) NOEXCEPT
{
    system::ifstream stream{ file };
    if (!stream.good())
        return false;

    out.assign(std::istreambuf_iterator<char>(stream), {});
    return true;
}

static void set_default_port(config::authorities& authorities,
    uint16_t port) NOEXCEPT
{
    for (auto& authority: authorities)
        if (is_zero(authority.port()))
            authority = { authority.ip(), port, authority.cidr() };
}

static void set_default_port(config::endpoints& endpoints,
    uint16_t port) NOEXCEPT
{
    for (auto& endpoint: endpoints)
        if (is_zero(endpoint.port()))
            endpoint = { endpoint.host(), port };
}

static void set_default_port(config::addresses& addresses,
    uint16_t port) NOEXCEPT
{
    for (auto& address: addresses)
    {
        if (is_zero(address.port()))
        {
            auto item = address.to_address_item(address.timestamp(),
                address.services());
            item.port = port;
            address = { std::move(item) };
        }
    }
}

// socks5
// ----------------------------------------------------------------------------

settings::socks5::socks5() NOEXCEPT
{
}

bool settings::socks5::proxied() const NOEXCEPT
{
    return is_nonzero(socks.port());
}

bool settings::socks5::authenticated() const NOEXCEPT
{
    return !(username.empty() && password.empty());
}

// sam
// ----------------------------------------------------------------------------

settings::sam::sam() NOEXCEPT
{
}

// geti2p.net/en/docs/api/samv3
// Destination, fixed prefix and length-prefixed certificate.
constexpr auto destination_size = 387_size;
constexpr auto certificate_position = 385_size;

// I2P has no ports.
constexpr uint16_t sam_port = 0;

// The destination (public) prefix of a private key, empty if truncated.
static data_chunk to_destination(const data_chunk& private_key) NOEXCEPT
{
    read::bytes::copy source(private_key);
    source.skip_bytes(certificate_position);
    const auto size = destination_size + source.read_2_bytes_big_endian();

    if (!source || private_key.size() < size)
        return {};

    return { private_key.begin(), std::next(private_key.begin(), size) };
}

// The address of a stored private key (base64), unspecified if invalid.
config::address settings::sam::to_self(const std::string& key) NOEXCEPT
{
    data_chunk private_key{};
    if (!decode_base64(private_key, key))
        return {};

    const auto destination = to_destination(private_key);
    if (destination.empty())
        return {};

    return address_item
    {
        unix_time(), service::node_none, i2p_t{ sha256_hash(destination) },
        sam_port
    };
}

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
code settings::sam::initialize() NOEXCEPT
{
    if (key_path.empty())
        return error::success;

    try
    {
        ifstream file{ key_path, ifstream::in };
        if (!file.good() || !std::getline(file, key) || key.empty())
        {
            key.clear();
            return error::success;
        }
    }
    catch (const std::exception&)
    {
        key.clear();
        return error::success;
    }

    self = to_self(key);
    if (!self)
    {
        key.clear();
        return error::sam_invalid_key;
    }

    return error::success;
}
BC_POP_WARNING()

bool settings::sam::bridged() const NOEXCEPT
{
    return is_nonzero(bridge.port());
}

bool settings::sam::authenticated() const NOEXCEPT
{
    return !(username.empty() && password.empty());
}

// tcp_server
// ----------------------------------------------------------------------------

settings::tcp_server::tcp_server(const std::string_view& logging_name) NOEXCEPT
  : name(logging_name)
{
}

bool settings::tcp_server::enabled() const NOEXCEPT
{
    return to_bool(connections);
}

steady_clock::duration settings::tcp_server::inactivity() const NOEXCEPT
{
    return minutes{ inactivity_minutes };
}

steady_clock::duration settings::tcp_server::expiration() const NOEXCEPT
{
    return minutes{ expiration_minutes };
}

io::endpoint settings::tcp_server::binding(size_t slot) const NOEXCEPT
{
    if (binds.empty())
        return {};

    return binds.at(slot % binds.size()).to_endpoint();
}

void settings::tcp_server::default_ports() NOEXCEPT
{
    set_default_port(binds, bind_port);
}

void settings::tcp_server::default_buffers() NOEXCEPT
{
    minimum_response = minimum_buffer;
}

// secure_server
// ----------------------------------------------------------------------------

settings::udp_server::udp_server(
    const std::string_view& logging_name) NOEXCEPT
  : tcp_server(logging_name)
{
    inactivity_minutes = 0;
    expiration_minutes = 0;
}

bool settings::udp_server::enabled() const NOEXCEPT
{
    return !clients.empty();
}

settings::secure_server::secure_server(
    const std::string_view& logging_name) NOEXCEPT
  : tcp_server(logging_name)
{
}

void settings::secure_server::default_ports() NOEXCEPT
{
    tcp_server::default_ports();
    set_default_port(safes, safe_port);
}

bool settings::secure_server::secure() const NOEXCEPT
{
    return false;
}

bool settings::secure_server::authenticate() const NOEXCEPT
{
    return false;
}

code settings::secure_server::initialize_context() NOEXCEPT
{
    return error::success;
}

settings::transport settings::secure_server::clear_context() const NOEXCEPT
{
    return {};
}

settings::transport settings::secure_server::secure_context() const NOEXCEPT
{
    return {};
}

// tls_server
// ----------------------------------------------------------------------------

settings::tls_server::tls_server(const std::string_view& logging_name) NOEXCEPT
  : secure_server(logging_name)
{
}

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
code settings::tls_server::initialize_context() NOEXCEPT
{
    if (context)
        return error::operation_failed;

    context = std::make_unique<tls::context>();
    if (safes.empty() || !tls_secured())
        return error::success;

    if (cert_path.empty())
        return error::tls_use_certificate;

    if (key_path.empty())
        return error::tls_use_private_key;

    std::string text{};
    if (!read_text(text, cert_path) || !context->set_chain(text))
        return error::tls_use_certificate;

    const auto key = read_text(text, key_path) &&
        context->set_key(text, key_pass);

    wipe(text.data(), text.size());
    if (!key)
        return error::tls_use_private_key;

    if (authenticate())
    {
        // Each certificate file of the directory is an anchor.
        context->set_verify(true, true);
        std::error_code ec{};
        std::filesystem::directory_iterator it{ cert_auth, ec };
        for (const std::filesystem::directory_iterator end{};
            !ec && it != end; it.increment(ec))
        {
            std::error_code ignore{};
            if (!it->is_regular_file(ignore))
                continue;

            if (!read_text(text, it->path()))
                return error::tls_set_add_verify;

            // A file without a certificate is not an anchor.
            if (text.find(certificate_prefix) != std::string::npos &&
                !context->add_anchors(text))
                return error::tls_set_add_verify;
        }

        if (ec)
            return error::tls_set_add_verify;
    }

    return error::success;
}
BC_POP_WARNING();

bool settings::tls_server::tls_secured() const NOEXCEPT
{
    return true;
}

bool settings::tls_server::secure() const NOEXCEPT
{
    return !safes.empty() && !cert_path.empty() && !key_path.empty();
}

bool settings::tls_server::authenticate() const NOEXCEPT
{
    return secure() && !cert_auth.empty();
}

settings::transport settings::tls_server::secure_context() const NOEXCEPT
{
    BC_ASSERT(context);
    return std::cref(*context);
}

// zmtp_server
// ----------------------------------------------------------------------------

settings::zmtp_server::zmtp_server(
    const std::string_view& logging_name) NOEXCEPT
  : secure_server(logging_name)
{
}

bool settings::zmtp_server::secure() const NOEXCEPT
{
    const system::data_chunk& secret = key;
    return !safes.empty() && !secret.empty();
}

bool settings::zmtp_server::authenticate() const NOEXCEPT
{
    return secure() && !certs.empty();
}

code settings::zmtp_server::initialize_context() NOEXCEPT
{
    if (context)
        return error::operation_failed;

    system::data_stack clients{};
    for (const system::data_chunk& cert: certs)
        clients.push_back(cert);

    context = std::make_unique<zmtp::context>(key, clients);

    if (!secure())
        return error::success;

    return context->curve() ? error::success : error::invalid_configuration;
}

settings::transport settings::zmtp_server::clear_context() const NOEXCEPT
{
    return std::cref(clear);
}

settings::transport settings::zmtp_server::secure_context() const NOEXCEPT
{
    BC_ASSERT(context);
    return std::cref(*context);
}

// http_server
// ----------------------------------------------------------------------------

// An advertisement without scheme or port is both http and https, and one
// without port takes the default port of its scheme.
void settings::http_server::default_ports() NOEXCEPT
{
    tls_server::default_ports();

    system::config::urls urls{};
    for (const auto& url: advertise)
    {
        const auto& scheme = url.scheme();
        const auto& host = url.host();
        if (!is_zero(url.port()))
        {
            urls.push_back(url);
        }
        else if (scheme.empty())
        {
            urls.emplace_back("http", host, bind_port);
            urls.emplace_back("https", host, safe_port);
        }
        else
        {
            urls.emplace_back(scheme, host,
                scheme == "https" ? safe_port : bind_port);
        }
    }

    advertise = std::move(urls);
}

code settings::http_server::initialize_context() NOEXCEPT
{
    if (const auto ec = tls_server::initialize_context())
        return ec;

    const auto unserved = [](const system::config::url& url) NOEXCEPT
    {
        return url.scheme() != "http" && url.scheme() != "https";
    };

    if (std::ranges::any_of(advertise, unserved))
        return error::invalid_configuration;

    host_names_ = config::to_host_names(hosts);
    origin_names_ = config::to_host_names(origins);
    return error::success;
}

const system::string_list& settings::http_server::host_names() const NOEXCEPT
{
    return host_names_;
}

const system::string_list& settings::http_server::origin_names() const NOEXCEPT
{
    return origin_names_;
}

// local
static config::credentials::const_iterator to_credential(
    const config::credentials& credentials,
    const hash_digest& digest) NOEXCEPT
{
    return std::find_if(credentials.begin(), credentials.end(),
        [&digest](const config::credential& credential) NOEXCEPT
        {
            return credential.digest() == digest;
        });
}

bool settings::http_server::authorize() const NOEXCEPT
{
    return !credentials.empty();
}

steady_clock::duration settings::http_server::authorize_timeout() const NOEXCEPT
{
    return seconds(authorize() ? authorize_timeout_seconds : 0u);
}

bool settings::http_server::authorized(const hash_digest& digest) const NOEXCEPT
{
    return to_credential(credentials, digest) != credentials.end();
}

bool settings::http_server::permitted(const hash_digest& digest,
    const std::string& method) const NOEXCEPT
{
    const auto credential = to_credential(credentials, digest);
    return credential != credentials.end() && credential->permitted(method);
}

// websocket_server
// ----------------------------------------------------------------------------

// [outbound]
// ----------------------------------------------------------------------------

bool settings::peer_outbound::enabled() const NOEXCEPT
{
    return settings::tcp_server::enabled()
        && to_bool(host_pool_capacity)
        && to_bool(connect_batch_size);
}

size_t settings::peer_outbound::minimum_address_count() const NOEXCEPT
{
    // Cannot overflow size_t as long as both are uint16_t.
    return connect_batch_size * peer_outbound::connections;
}

steady_clock::duration settings::peer_outbound::seeding_timeout() const NOEXCEPT
{
    return seconds(seeding_timeout_seconds);
}

// [inbound]
// ----------------------------------------------------------------------------

config::address settings::peer_inbound::first_self() const NOEXCEPT
{
    return selfs.empty() ? config::address{} : selfs.front();
}

bool settings::peer_inbound::advertise() const NOEXCEPT
{
    return enabled() && (!selfs.empty() || bridged());
}

bool settings::peer_inbound::enabled() const NOEXCEPT
{
    return settings::tcp_server::enabled() && (!binds.empty() || bridged());
}

// [manual]
// ----------------------------------------------------------------------------

void settings::peer_manual::initialize() NOEXCEPT
{
    BC_ASSERT_MSG(friends.empty(), "friends not empty");

    // Dynamic conversion of peers is O(N^2), so set on initialize. Converts
    // endpoints to addresses, so produces default address for any hosts that
    // are DNS names (i.e. not IP addresses).
    friends = system::projection<network::config::addresses>(peers);
}

bool settings::peer_manual::peered(const address_item& item) const NOEXCEPT
{
    // Friends should be mapped from peers by initialize().
    return contains(friends, item);
}

bool settings::peer_manual::enabled() const NOEXCEPT
{
    // connections field unused, this applies only to initial configuration of
    // manual connections, as they can be added.
    return /* settings::tcp_server::enabled() && */ !peers.empty();
}

// [network]
// ----------------------------------------------------------------------------

static_assert(heading::maximum_payload(true) == 4'000'000);
static_assert(heading::maximum_payload(false) == 1'800'003);

static uint32_t identifier_from_context(chain::selection context) NOEXCEPT
{
    switch (context)
    {
        case chain::selection::mainnet:  return 3652501241;
        case chain::selection::testnet3: return 118034699;
        case chain::selection::testnet4: return 675223068;
        case chain::selection::regtest:  return 3669344250;
        case chain::selection::signet:   return 1087308554;
        case chain::selection::testnet5: return 1163282758;
        case chain::selection::litecoin: return 3686187259;
        default: return 0;
    }
}

settings::settings(chain::selection context) NOEXCEPT
  : network(context),
    outbound{ context },
    inbound{ context },
    manual{ context },
    identifier(identifier_from_context(context))
{
}

// Derived values are read and computed here, and are const thereafter.
code settings::initialize() NOEXCEPT
{
    peer.identifier = identifier;

    // Friends mapped before peer ports defaulted, so peer configured without
    // port matches its address on any port.
    manual.initialize();

    inbound.default_buffers();
    outbound.default_buffers();
    manual.default_buffers();

    const auto port = inbound.bind_port;
    inbound.default_ports();
    set_default_port(inbound.selfs, port);
    set_default_port(manual.peers, port);
    set_default_port(outbound.seeds, port);
    return inbound.initialize();
}

settings::transport settings::peer_context() const NOEXCEPT
{
    return std::cref(peer);
}

size_t settings::threads_() const NOEXCEPT
{
    // Zero implies the lesser of hardware threads and the default cap.
    return to_bool(threads) ? threads :
        std::min(cores(), maximum_default_threads);
}

// Randomized from 50% to maximum milliseconds (specified in seconds).
steady_clock::duration settings::retry_timeout() const NOEXCEPT
{
    const auto from = retry_timeout_seconds * 500_u64;
    const auto to = retry_timeout_seconds * 1'000_u64;
    return milliseconds{ system::maybe_random::next(from, to) };
}

steady_clock::duration settings::channel_handshake() const NOEXCEPT
{
    return seconds(handshake_timeout_seconds);
}

steady_clock::duration settings::channel_heartbeat() const NOEXCEPT
{
    return minutes(channel_heartbeat_minutes);
}

steady_clock::duration settings::maximum_skew() const NOEXCEPT
{
    return minutes(maximum_skew_minutes);
}

steady_clock::duration settings::request_timeout() const NOEXCEPT
{
    return seconds(request_timeout_seconds);
}

std::filesystem::path settings::file() const NOEXCEPT
{
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    return path / "peers.cache";
    BC_POP_WARNING()
}

bool settings::gossip_v2() const NOEXCEPT
{
    // Only tor and i2p addresses are unrepresentable in the v1 protocol.
    return gossip_tor || gossip_i2p;
}

// Randomized from 50% to maximum milliseconds (specified in seconds).
steady_clock::duration settings::connect_timeout(
    const tcp_server& options) const NOEXCEPT
{
    const auto specified = options.connect_timeout_seconds;
    const auto fallback = connect_timeout_seconds;
    const auto seconds_ = to_bool(specified) ? specified : fallback;

    const auto from = seconds_ * 500_u64;
    const auto to = seconds_ * 1'000_u64;
    return milliseconds{ system::maybe_random::next(from, to) };
}

uint32_t settings::rate_limited(const tcp_server& options) const NOEXCEPT
{
    const auto both = to_bool(rate_limit) && to_bool(options.rate_limit);
    const auto lesser = std::min(rate_limit, options.rate_limit);
    const auto greater = std::max(rate_limit, options.rate_limit);
    return both ? lesser : greater;
}

bool settings::connectable(const address_item& item) const NOEXCEPT
{
    // A proxy connects by name, otherwise only an ip address is routable.
    return is_v4(item.address) || is_v6(item.address) ||
        is_cjdns(item.address) || (outbound.proxied() && is_named(item.address));
}

bool settings::gossiped(const address_item& item) const NOEXCEPT
{
    switch (item.address.index())
    {
        case ipv4_t::id:
            return gossip_ipv4;
        case ipv6_t::id:
        case cjdns_t::id:
            return gossip_ipv6;
        case torv3_t::id:
            return gossip_tor;
        case i2p_t::id:
            return gossip_i2p;
        default:
            return false;
    }
}

bool settings::unsupported(const address_item& item) const NOEXCEPT
{
    return to_bool(bit_and(item.services, invalid_services));
}

bool settings::blacklisted(const address_item& item) const NOEXCEPT
{
    return contains(blacklists, item);
}

bool settings::whitelisted(const address_item& item) const NOEXCEPT
{
    return whitelists.empty() || contains(whitelists, item);
}

bool settings::excluded(const address_item& item) const NOEXCEPT
{
    return !is_specified(item)
        || !gossiped(item)
        || unsupported(item)
        || manual.peered(item)
        || blacklisted(item)
        || !whitelisted(item);
}

} // namespace network
} // namespace libbitcoin
