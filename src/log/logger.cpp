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
#include <bitcoin/network/log/logger.hpp>

#include <bitcoin/network/log/levels.hpp>
#include <bitcoin/network/log/timer.hpp>
#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/define.hpp>

namespace libbitcoin {
namespace network {
    
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

logger::logger() NOEXCEPT
  : logger(processing_priority::low)
{
}

logger::logger(processing_priority priority) NOEXCEPT
  : pool_(one, priority)
{
}

logger::~logger() NOEXCEPT
{
    stop();

    if (!pool_.join())
    {
        BC_ASSERT_MSG(false, "failed to join logger threadpool");
        std::abort();
    }
}

logger::writer logger::write(uint8_t level) const NOEXCEPT
{
    return { *this, level };
}

bool logger::stranded() const NOEXCEPT
{
    return strand_.running_in_this_thread();
}

// stop
// ----------------------------------------------------------------------------
// Threadpool started on construct, can only be stopped.

void logger::stop(uint8_t level) NOEXCEPT
{
    stop({}, level);
}

void logger::stop(const std::string& message, uint8_t level) NOEXCEPT
{
    stop(error::service_stopped, message, level);
}

void logger::stop(const code& ec, const std::string& message,
    uint8_t level) NOEXCEPT
{
    // Guard subscribers.
    stopped_.store(true);

    // Protect pool and subscribers (idempotent but not thread safe).
    io::post(strand_,
        std::bind(&logger::do_stop,
            this, ec, zulu_time(), message, level));
}

bool logger::stopped() const NOEXCEPT
{
    return stopped_.load();
}

// private
void logger::do_stop(const code& ec, time_t zulu, const std::string& message,
    uint8_t level) NOEXCEPT
{
    BC_ASSERT(stranded());

    // Subscriber asserts if stopped with a success code.
    message_subscriber_.stop(ec, level, zulu, message);
    event_subscriber_.stop(ec, {}, {}, {});

    // Stop threadpool keep-alive, all work must self-terminate to affect join.
    pool_.stop();
 }

// messages
// ----------------------------------------------------------------------------

// protected
void logger::notify(const code& ec, uint8_t level,
    std::string&& message) const NOEXCEPT
{
    io::post(strand_,
        std::bind(&logger::do_notify_message, this, ec, level, zulu_time(),
            std::move(message)));
}

// private
void logger::do_notify_message(const code& ec, uint8_t level, time_t zulu,
    const std::string& message) const NOEXCEPT
{
    BC_ASSERT(stranded());
    message_subscriber_.notify(ec, level, zulu, message);
}

void logger::subscribe_messages(const interest::ptr& value,
    message_notifier&& handler) const NOEXCEPT
{
    if (stopped())
    {
        value->set(zero);
        handler(error::service_stopped, {}, {}, {});
        return;
    }

    const std::weak_ptr<interest> weak{ value };
    io::post(strand_,
        std::bind(&logger::do_subscribe_messages,
            this, weak, std::move(handler)));
}

// private
void logger::update_interest(topic subject, uint64_t from,
    uint64_t to) const NOEXCEPT
{
    auto& counts = (subject == topic::events) ? events_ : interest_;
    for (size_t level{}; level < counts.size(); ++level)
    {
        const auto was = system::get_right(from, level);
        const auto is = system::get_right(to, level);

        if (is && !was)
            ++counts.at(level);
        else if (was && !is)
            --counts.at(level);
    }
}

// private
void logger::do_subscribe_messages(const std::weak_ptr<interest>& weak,
    const message_notifier& handler) const NOEXCEPT
{
    BC_ASSERT(stranded());
    message_subscriber_.subscribe(
        [weak, notify = handler](const code& ec, uint8_t level,
            time_t zulu, const std::string& message) NOEXCEPT
        {
            const auto value = weak.lock();
            if (!value)
                return false;

            if (!ec && !value->contains(level))
                return true;

            if (notify(ec, level, zulu, message) && !ec)
                return true;

            value->set(zero);
            return false;
        });
}

// interest
// ----------------------------------------------------------------------------

logger::interest::interest(const logger& log, uint64_t mask,
    topic subject) NOEXCEPT
  : log_(log), subject_(subject), mask_(mask)
{
    log_.update_interest(subject_, zero, mask);
}

logger::interest::~interest() NOEXCEPT
{
    set(zero);
}

uint64_t logger::interest::set(uint64_t mask) NOEXCEPT
{
    const auto previous = mask_.exchange(mask);
    log_.update_interest(subject_, previous, mask);
    return previous;
}

void logger::interest::enable(uint64_t mask) NOEXCEPT
{
    const auto previous = mask_.fetch_or(mask);
    log_.update_interest(subject_, previous, system::bit_or(previous, mask));
}

void logger::interest::disable(uint64_t mask) NOEXCEPT
{
    const auto keep = system::bit_not(mask);
    const auto previous = mask_.fetch_and(keep);
    log_.update_interest(subject_, previous, system::bit_and(previous, keep));
}

uint64_t logger::interest::toggle(uint64_t mask) NOEXCEPT
{
    const auto previous = mask_.fetch_xor(mask);
    log_.update_interest(subject_, previous, system::bit_xor(previous, mask));
    return previous;
}

bool logger::interest::contains(uint8_t level) const NOEXCEPT
{
    return level < bits<uint64_t> && system::get_right(mask_.load(), level);
}

// events
// ----------------------------------------------------------------------------

// An uninteresting event is not posted, so cannot backlog the strand.
void logger::fire(uint8_t event_, uint64_t value) const NOEXCEPT
{
    if (!subscribed(event_))
        return;

    io::post(strand_,
        std::bind(&logger::do_notify_event,
            this, event_, event_value{ value }, fine_clock::now()));
}

void logger::fire(uint8_t event_, const object& value) const NOEXCEPT
{
    if (!subscribed(event_))
        return;

    io::post(strand_,
        std::bind(&logger::do_notify_event,
            this, event_, event_value{ value }, fine_clock::now()));
}

// private
void logger::do_notify_event(uint8_t event_, const event_value& value,
    const time& point) const NOEXCEPT
{
    BC_ASSERT(stranded());
    event_subscriber_.notify(error::success, event_, value, point);
}

void logger::subscribe_events(const interest::ptr& value,
    event_notifier&& handler) const NOEXCEPT
{
    if (stopped())
    {
        value->set(zero);
        handler(error::service_stopped, {}, {}, {});
        return;
    }

    const std::weak_ptr<interest> weak{ value };
    io::post(strand_,
        std::bind(&logger::do_subscribe_events,
            this, weak, std::move(handler)));
}

// Network and consensus codes are mapped by network, others by the mapper.
void logger::fire(uint8_t event_, const code& ec) const NOEXCEPT
{
    auto value = reasons::to_reason(ec);
    const auto mapper = reasons_.load();
    if (value == reasons::other && !is_null(mapper))
        value = mapper(ec);

    fire(event_, value);
}

void logger::set_reasons(reasons::mapper value) const NOEXCEPT
{
    reasons_.store(value);
}

// private
bool logger::subscribed(uint8_t event_) const NOEXCEPT
{
    return event_ < events_.size() && !is_zero(events_.at(event_).load());
}

// private
void logger::do_subscribe_events(const std::weak_ptr<interest>& weak,
    const event_notifier& handler) const NOEXCEPT
{
    BC_ASSERT(stranded());
    event_subscriber_.subscribe(
        [weak, notify = handler](const code& ec, uint8_t event_,
            const event_value& value, const time& point) NOEXCEPT
        {
            const auto held = weak.lock();
            if (!held)
                return false;

            if (!ec && !held->contains(event_))
                return true;

            if (notify(ec, event_, value, point) && !ec)
                return true;

            held->set(zero);
            return false;
        });
}

BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
