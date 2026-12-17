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
#include <bitcoin/network/net/proxy.hpp>

#include <bitcoin/network/define.hpp>
#include <bitcoin/network/log/log.hpp>

// stackoverflow.com/questions/7754695/boost-asio-async-write-how-to-not-
// interleaving-async-write-calls

namespace libbitcoin {
namespace network {

// Shared pointers required in handler parameters so closures control lifetime.
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

using namespace std::placeholders;

// Send cycle (send continues until queue is empty).
// ----------------------------------------------------------------------------
// private

// Memory of queue entry apart from its payload: writer closure with
// its bound pointers, queue slot, control blocks and message
// object. Bounds queue depth implicitly, as flood of small messages
// is charged its estimated cost, not its smaller wire size.
constexpr size_t entry_size = 256;

// Charges the entry against the backlog, false if refused.
bool proxy::charge(pending& write_) NOEXCEPT
{
    BC_ASSERT(stranded());

    write_.cost = system::ceilinged_add(write_.cost, entry_size);

    // An entry is admitted regardless of cost if no other is charged.
    const auto idle = is_zero(backlog_);
    if (!idle && system::ceilinged_add(backlog_, write_.cost) >
        maximum_backlog_)
    {
        // zeromq messages are sequenced, so drops are acceptable.
        if (socket_->zeromq())
        {
            LOGS("Dropped message on congested channel [" << endpoint() << "].");
            write_.handler(error::message_dropped, zero);
            return false;
        }

        LOGS("Stopping congested channel [" << endpoint() << "].");
        stop(error::channel_backlog);
        return false;
    }

    backlog_ = system::ceilinged_add(backlog_, write_.cost);
    return true;
}

// A bound entry is an lvalue, moved to the queue from its binding.
void proxy::do_write(pending& write_, bool notification) NOEXCEPT
{
    BC_ASSERT(stranded());

    if (stopped())
    {
        // Does not queue new work or invoke handler after stop.
        LOGQ("Payload write abort [" << endpoint() << "].");
        return;
    }

    // Solicited write (response) is paced by request that provoked it.
    // Notification must be charged as recipient can force accumulation.
    if (notification)
    {
        if (!charge(write_))
            return;
    }
    else
    {
        write_.cost = zero;
    }

    const auto started = !queue_.empty();
    queue_.push_back(std::move(write_));

    // Start the asynchronous loop if it wasn't already started.
    if (!started)
        write();
}

// A write invoked by a completion within the loop is invoked by the loop.
void proxy::write() NOEXCEPT
{
    BC_ASSERT(stranded());
    if (looping_)
    {
        again_ = true;
        return;
    }

    // Invokes oldest writer on queue, completion invokes
    // handle_write. Its writes are held for next writer while
    // another is queued, and held write completes on settle.
    looping_ = true;
    do
    {
        again_ = false;
        if (queue_.empty())
            break;

        writing_ = true;
        socket_->hold(queue_.size() > one);
        queue_.front().call();
        socket_->settle();
    }
    while (again_);
    looping_ = false;
}

void proxy::handle_write(const code& ec, size_t bytes) NOEXCEPT
{
    BC_ASSERT(stranded());
    if (queue_.empty())
        return;

    // The last queued writer releases any writes that remain held.
    if (!stopped() && is_one(queue_.size()) && socket_->holding())
    {
        socket_->release(std::bind(&proxy::handle_write,
            shared_from_this(), ec, bytes));
        return;
    }

    // The completed write is not charged against a handler send.
    backlog_ = system::floored_subtract(backlog_, queue_.front().cost);

    // Handler precedes pop so handler send does not start second write loop
    // (non-empty queue defers start to pop below).
    const auto handler = std::move(queue_.front().handler);
    handler(ec, bytes);
    queue_.pop_front();

    // All handlers must be invoked unless stopped, so continue despite code.
    if (!stopped())
        write();
}

// Throttle (sent bytes are allocated time at the configured rate).
// ----------------------------------------------------------------------------
// private
// Applied to every send, so deferral delays next queued write.

// Nanoseconds allocated to the transmission of bytes at the given rate.
inline steady_clock::duration to_allocation(size_t bytes,
    uint32_t rate) NOEXCEPT
{
    using namespace system;
    constexpr auto nanos = 1'000'000'000_u64;

    // Overflow implies an unusable rate/size, saturated at the type maximum.
    const auto span = ceilinged_multiply<uint64_t>(bytes, nanos) / rate;
    return nanoseconds{ limit<nanoseconds::rep>(span) };
}

count_handler proxy::counted(count_handler&& handler) NOEXCEPT
{
    return std::bind(&proxy::handle_counted,
        shared_from_this(), _1, _2, std::move(handler));
}

void proxy::count_received(size_t bytes) NOEXCEPT
{
    received_ = system::ceilinged_add(received_.load(), bytes);
}

void proxy::handle_counted(const code& ec, size_t bytes,
    const count_handler& handler) NOEXCEPT
{
    count_received(bytes);
    handler(ec, bytes);
}

count_handler proxy::metered(count_handler&& handler) NOEXCEPT
{
    // Stamped at issue, so only transmission time is credited against
    // allocation. Time spent idle between sends earns nothing.
    return std::bind(&proxy::handle_metered,
        shared_from_this(), _1, _2, steady_clock::now(), std::move(handler));
}

steady_clock::duration proxy::unconsumed(size_t bytes,
    const steady_clock::time_point& start) const NOEXCEPT
{
    BC_ASSERT(stranded());

    // Stop is never deferred, and a null throttle implies no rate limit.
    if (!throttle_ || stopped())
        return {};

    const auto allocated = to_allocation(bytes, rate_limit_);
    const auto consumed = steady_clock::now() - start;
    return consumed < allocated ? allocated - consumed :
        steady_clock::duration{};
}

void proxy::handle_metered(const code& ec, size_t bytes,
    const steady_clock::time_point& start,
    const count_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());
    sent_ = system::ceilinged_add(sent_.load(), bytes);
    writing();
    writing_ = false;

    // A send that consumed its full allocation is not deferred.
    const auto delay = unconsumed(bytes, start);
    if (is_zero(delay.count()))
    {
        handler(ec, bytes);
        return;
    }

    // Handler is posted to the strand, and fired by stop (canceled).
    throttle_->start(std::bind(&proxy::handle_charge,
        shared_from_this(), _1, ec, bytes, handler), delay);
}

void proxy::handle_charge(const code&, const code& ec, size_t bytes,
    const count_handler& handler) NOEXCEPT
{
    BC_ASSERT(stranded());

    // The timer code is discarded, as the send result is what is reported.
    handler(ec, bytes);
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace network
} // namespace libbitcoin
