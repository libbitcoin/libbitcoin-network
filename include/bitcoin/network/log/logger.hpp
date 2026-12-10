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
#ifndef LIBBITCOIN_NETWORK_LOG_LOGGER_HPP
#define LIBBITCOIN_NETWORK_LOG_LOGGER_HPP

#include <atomic>
#include <chrono>
#include <sstream>
#include <bitcoin/network/async/async.hpp>
#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/levels.hpp>
#include <bitcoin/network/log/reasons.hpp>

namespace libbitcoin {
namespace network {
namespace rpc { struct value_t; }

/// Thread safe logging class.
/// Must be kept in scope until last logger::writer instance is destroyed.
/// Emits streaming writer that commits message upon destruct.
/// Provides subscription to std::string message commitments.
/// Stoppable with optional termination code and message.
class BCT_API logger final
{
public:
    typedef unsubscriber<uint8_t, time_t, const std::string&> message_subscriber;
    typedef message_subscriber::handler message_notifier;

    using time = fine_clock::time_point;
    typedef std::shared_ptr<const rpc::value_t> object;
    typedef std::variant<uint64_t, object> event_value;
    typedef unsubscriber<uint8_t, const event_value&, const time&>
        event_subscriber;
    typedef event_subscriber::handler event_notifier;

    /// Integer of the event value, zero if the value is an object.
    static inline uint64_t to_integer(const event_value& value) NOEXCEPT
    {
        const auto integer = std::get_if<uint64_t>(&value);
        return is_null(integer) ? zero : *integer;
    }

    /// Use to initialize timer events.
    static time now() NOEXCEPT { return fine_clock::now(); }

    /// Streaming log writer (std::ostringstream), not thread safe.
    class writer final
    {
    public:
        DELETE_COPY_MOVE(writer);

        inline writer(const logger& log, uint8_t level) NOEXCEPT
          : log_(log), level_(level)
        {
        }

        inline ~writer() NOEXCEPT
        {
            // log_.notify() cannot be non-const in destructor.
            BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
            log_.notify(error::success, level_, stream_.str());
            BC_POP_WARNING()
        }

        template <typename Type>
        inline std::ostream& operator<<(const Type& message) NOEXCEPT
        {
            BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
            stream_ << message;
            BC_POP_WARNING()
            return stream_;
        }

    private:
        // This is thread safe.
        // This cannot be declared mutable.
        const logger& log_;
        const uint8_t level_;

        // This is not thread safe.
        std::ostringstream stream_{};
    };

    /// The subject of an interest, message levels or events.
    enum class topic
    {
        messages,
        events
    };

    /// Thread safe interest of a subscription (bit = level or event).
    class BCT_API interest final
    {
    public:
        typedef std::shared_ptr<interest> ptr;

        DELETE_COPY_MOVE(interest);

        /// Hold interest in the levels (or events) of the mask.
        interest(const logger& log, uint64_t mask=zero,
            topic subject=topic::messages) NOEXCEPT;

        /// Release all interest.
        ~interest() NOEXCEPT;

        /// Replace the mask, returning the previous mask.
        uint64_t set(uint64_t mask) NOEXCEPT;

        /// Add or remove interest in the levels of the mask.
        void enable(uint64_t mask) NOEXCEPT;
        void disable(uint64_t mask) NOEXCEPT;

        /// Flip the levels of the mask, returning the previous mask.
        uint64_t toggle(uint64_t mask) NOEXCEPT;

        /// True if interested in the level (or event).
        bool contains(uint8_t level) const NOEXCEPT;

    private:
        // These are thread safe.
        const logger& log_;
        const topic subject_;
        std::atomic<uint64_t> mask_;
    };

    DELETE_COPY_MOVE(logger);

    /// Construct a started (live) logger.
    logger() NOEXCEPT;

    /// Construct a started (live) logger with the given thread priority.
    logger(processing_priority priority) NOEXCEPT;

    /// Block on logger threadpool join.
    ~logger() NOEXCEPT;

    /// Obtain streaming writer (must destruct before this).
    writer write(uint8_t level) const NOEXCEPT;

    /// True if any message interest holds the level.
    inline bool enabled(uint8_t level) const NOEXCEPT
    {
        return level < interest_.size() &&
            !is_zero(interest_.at(level).load());
    }

    /// True if any event interest holds the event.
    bool subscribed(uint8_t event_) const NOEXCEPT;

    /// Fire event with optional value, recorded with current time.
    /// Not dispatched unless an event interest holds the event.
    void fire(uint8_t event_, uint64_t value=zero) const NOEXCEPT;

    /// Fire event with object as its value, recorded with current time.
    void fire(uint8_t event_, const object& value) const NOEXCEPT;

    /// Fire event with the closure reason of the code as its value.
    void fire(uint8_t event_, const code& ec) const NOEXCEPT;

    /// Map closure codes of categories above network (otherwise other).
    void set_reasons(reasons::mapper value) const NOEXCEPT;

    /// Fire event with value as duration start to now, in specified unints.
    template <typename Time = milliseconds>
    inline void span(uint8_t event_, const time& start) const NOEXCEPT
    {
        // value parameter is time span in Time units.
        fire(event_, std::chrono::duration_cast<Time>(now() - start).count());
    }

    /// If stopped, handler invoked with error::subscriber_stopped/defaults and
    /// dropped. Otherwise held until stop/drop. False if failed.
    /// Messages and events filtered by interest, which is released on drop.
    void subscribe_messages(const interest::ptr& value,
        message_notifier&& handler) const NOEXCEPT;
    void subscribe_events(const interest::ptr& value,
        event_notifier&& handler) const NOEXCEPT;

    /// Stop subscribers/pool with final message/empty posted to subscribers.
    void stop(const code& ec, const std::string& message, uint8_t level) NOEXCEPT;
    void stop(const std::string& message, uint8_t level=levels::quitting) NOEXCEPT;
    void stop(uint8_t level=levels::quitting) NOEXCEPT;
    bool stopped() const NOEXCEPT;

protected:
    bool stranded() const NOEXCEPT;
    void notify(const code& ec, uint8_t level,
        std::string&& message) const NOEXCEPT;

private:
    void update_interest(topic subject, uint64_t from,
        uint64_t to) const NOEXCEPT;
    void do_subscribe_messages(const std::weak_ptr<interest>& weak,
        const message_notifier& handler) const NOEXCEPT;
    void do_notify_message(const code& ec, uint8_t level, time_t zulu,
        const std::string& message) const NOEXCEPT;

    void do_subscribe_events(const std::weak_ptr<interest>& weak,
        const event_notifier& handler) const NOEXCEPT;
    void do_notify_event(uint8_t event, const event_value& value,
        const time& point) const NOEXCEPT;

    void do_stop(const code& ec, time_t zulu, const std::string& message,
        uint8_t level) NOEXCEPT;

    // This is protected by strand.
    threadpool pool_;

    // These are thread safe.
    std::atomic_bool stopped_{ false };
    mutable std::array<std::atomic<size_t>, bits<uint64_t>> interest_{};
    mutable std::array<std::atomic<size_t>, bits<uint64_t>> events_{};
    mutable std::atomic<reasons::mapper> reasons_{};
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    mutable io::strand strand_{ pool_.service().get_executor() };
    BC_POP_WARNING()

    // Protected by strand.
    // notify()/do_notify() can be const because of mutable subscriber.
    mutable message_subscriber message_subscriber_{};
    mutable event_subscriber event_subscriber_{};
};

} // namespace network
} // namespace libbitcoin

#endif
