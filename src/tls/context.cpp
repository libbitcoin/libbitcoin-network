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
#include <bitcoin/network/tls/context.hpp>

#include <chrono>
#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
namespace tls {

using namespace system;

constexpr std::string_view certificate_label{ "CERTIFICATE" };

static bool is_framed(const data_chunk& der) NOEXCEPT
{
    x509::der::reader source{ der };
    source.read_encoding(x509::der::sequence_tag);
    return source.is_complete();
}

context::context() NOEXCEPT
{
}

context::~context() NOEXCEPT
{
    wipe(key_);
    wipe(key384_);
}

bool context::set_chain(const std::string& text) NOEXCEPT
{
    x509::pems blocks{};
    if (!x509::decode_pem(blocks, text))
        return false;

    chain value{};
    x509::certificate leaf{};
    for (const auto& block: blocks)
    {
        if (block.label != certificate_label)
            continue;

        if (value.empty() ? !x509::parse(leaf, block.data) :
            !is_framed(block.data))
            return false;

        // Leaf key signs, ECDSA only.
        if (value.empty() && (leaf.key_type != x509::key_type::ec))
            return false;

        value.push_back(block.data);
    }

    if (value.empty())
        return false;

    chain_ = std::move(value);
    public_key_ = leaf.public_key;
    if (!matches())
    {
        chain_.clear();
        public_key_.clear();
        return false;
    }

    return true;
}

bool context::set_key(const std::string& text,
    const std::string& password) NOEXCEPT
{
    x509::secret value{};
    x509::secret384 value384{};
    const auto is256 = x509::decode_private_key(value, text, password);
    if (!is256 && !x509::decode_private_key(value384, text, password))
        return false;

    auto previous = key_;
    auto previous384 = key384_;
    const auto previous_curve = curve_;
    const auto previous_has_key = has_key_;
    key_ = value;
    key384_ = value384;
    curve_ = is256 ? x509::curve::secp256r1 : x509::curve::secp384r1;
    has_key_ = true;

    const auto matched = matches();
    if (!matched)
    {
        key_ = previous;
        key384_ = previous384;
        curve_ = previous_curve;
        has_key_ = previous_has_key;
    }

    wipe(value);
    wipe(value384);
    wipe(previous);
    wipe(previous384);
    return matched;
}

bool context::add_anchors(const std::string& text) NOEXCEPT
{
    x509::certificates certificates{};
    if (!x509::parse(certificates, text))
        return false;

    anchors_.insert(anchors_.cend(), certificates.cbegin(),
        certificates.cend());
    return true;
}

void context::set_verify(bool request, bool require) NOEXCEPT
{
    request_ = request;
    require_ = request && require;
}

void context::set_time(uint64_t seconds) NOEXCEPT
{
    time_ = seconds;
}

void context::set_offer(const offer& value) NOEXCEPT
{
    offer_ = value;
}

void context::set_name(const std::string& name) NOEXCEPT
{
    name_ = name;
}

void context::set_unanchored(bool value) NOEXCEPT
{
    unanchored_ = value;
}

bool context::is_ready() const NOEXCEPT
{
    return has_key_ && !chain_.empty();
}

bool context::is_client_ready() const NOEXCEPT
{
    const auto trusted = unanchored_ || !anchors_.empty();
    return trusted && (has_key_ == !chain_.empty());
}

const context::chain& context::certificates() const NOEXCEPT
{
    return chain_;
}

x509::curve context::curve() const NOEXCEPT
{
    return curve_;
}

const x509::secret& context::key() const NOEXCEPT
{
    return key_;
}

const x509::secret384& context::key384() const NOEXCEPT
{
    return key384_;
}

const x509::certificates& context::anchors() const NOEXCEPT
{
    return anchors_;
}

bool context::request() const NOEXCEPT
{
    return request_;
}

bool context::require() const NOEXCEPT
{
    return require_;
}

const context::offer& context::offered() const NOEXCEPT
{
    return offer_;
}

const std::string& context::name() const NOEXCEPT
{
    return name_;
}

bool context::unanchored() const NOEXCEPT
{
    return unanchored_;
}

uint64_t context::time() const NOEXCEPT
{
    if (is_nonzero(time_))
        return time_;

    using namespace std::chrono;
    const auto now = system_clock::now().time_since_epoch();
    return possible_narrow_sign_cast<uint64_t>(
        duration_cast<seconds>(now).count());
}

template <typename Curve>
static bool is_public(const typename Curve::secret_t& key,
    const data_chunk& expected) NOEXCEPT
{
    typename Curve::point_t point{};
    return Curve::public_key(point, key) && std::equal(point.cbegin(),
        point.cend(), expected.cbegin(), expected.cend());
}

// A key or chain set alone matches, the pair must share the public key.
bool context::matches() const NOEXCEPT
{
    if (!has_key_ || public_key_.empty())
        return true;

    return (curve_ == x509::curve::secp256r1) ?
        is_public<secp256r1>(key_, public_key_) :
        is_public<secp384r1>(key384_, public_key_);
}

} // namespace tls

std::string_view tls_library() NOEXCEPT
{
    return "internal tls 1.3";
}

} // namespace network
} // namespace libbitcoin
