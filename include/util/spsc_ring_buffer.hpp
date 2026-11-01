#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>

namespace util {

// Lock-free single-producer / single-consumer ring buffer.
//
// Typical firmware use: an interrupt handler or acquisition thread produces
// samples, a worker thread consumes them, and neither side ever blocks.
//
// Design notes (computer-architecture relevant):
//  * Capacity must be a power of two, so `index & (Capacity - 1)` replaces a
//    slow modulo division.
//  * head_ and tail_ are monotonically increasing counters; the slot index is
//    derived from them. That way all Capacity slots are usable and
//    full/empty never get confused.
//  * head_ and tail_ live on separate 64-byte cache lines (alignas). Without
//    that, producer and consumer would keep invalidating each other's cache
//    line ("false sharing") even though they write different variables.
//  * release/acquire ordering: the producer writes the slot, then publishes
//    head_ with release; the consumer reads head_ with acquire before reading
//    the slot. This guarantees the consumer sees the finished data.
template <typename T, std::size_t Capacity>
class SpscRingBuffer {
    static_assert(Capacity >= 2, "Capacity must be at least 2");
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    // Producer side only.
    bool push(const T& value) {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        const std::size_t tail = tail_.load(std::memory_order_acquire);
        if (head - tail == Capacity) {
            return false;  // full
        }
        buffer_[head & kMask] = value;
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    // Consumer side only.
    std::optional<T> pop() {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        const std::size_t head = head_.load(std::memory_order_acquire);
        if (head == tail) {
            return std::nullopt;  // empty
        }
        T value = buffer_[tail & kMask];
        tail_.store(tail + 1, std::memory_order_release);
        return value;
    }

    // Approximate when both sides are running; exact when idle.
    std::size_t size() const {
        return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire);
    }

    bool empty() const { return size() == 0; }

    static constexpr std::size_t capacity() { return Capacity; }

private:
    static constexpr std::size_t kMask = Capacity - 1;
    static constexpr std::size_t kCacheLine = 64;

    alignas(kCacheLine) std::atomic<std::size_t> head_{0};
    alignas(kCacheLine) std::atomic<std::size_t> tail_{0};
    alignas(kCacheLine) std::array<T, Capacity> buffer_{};
};

}  // namespace util
