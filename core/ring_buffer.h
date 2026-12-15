#pragma once
// Fixed-size ring buffer, no dynamic memory.
// Safe for single-writer, single-reader only (e.g., interrupt writes and main loop reads).
// Actual capacity = N minus 1 (one slot left empty to distinguish full from empty).
#include <stdint.h>

namespace mc {

template <typename T, uint16_t N>
class RingBuffer {
    static_assert(N >= 2U, "N must be at least 2");
    static_assert((N & (N - 1U)) == 0U, "N must be a power of 2");

public:
    // Pushes an element. false = buffer is full (element not added).
    bool push(const T& value) {
        const uint16_t h    = head_;
        const uint16_t next = static_cast<uint16_t>((h + 1U) & (N - 1U));
        if (next == tail_) { return false; }
        buf_[h] = value;
        __atomic_thread_fence(__ATOMIC_RELEASE);  // Data written first, then index updated
        head_ = next;
        return true;
    }

    // Pops an element. false = buffer is empty.
    bool pop(T& out) {
        const uint16_t t = tail_;
        if (t == head_) { return false; }
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        out = buf_[t];
        __atomic_thread_fence(__ATOMIC_RELEASE);
        tail_ = static_cast<uint16_t>((t + 1U) & (N - 1U));
        return true;
    }

    // Peeks at next element without removing. false = empty.
    bool peek(T& out) const {
        const uint16_t t = tail_;
        if (t == head_) { return false; }
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        out = buf_[t];
        return true;
    }

    // Should only be called from reader side (main loop).
    void clear() { tail_ = head_; }

    uint16_t size() const {
        return static_cast<uint16_t>((head_ - tail_) & (N - 1U));
    }
    uint16_t capacity() const { return static_cast<uint16_t>(N - 1U); }
    bool empty() const { return head_ == tail_; }
    bool full() const { return static_cast<uint16_t>((head_ + 1U) & (N - 1U)) == tail_; }

private:
    T buf_[N] = {};
    volatile uint16_t head_ = 0;  // Next write position
    volatile uint16_t tail_ = 0;  // Next read position
};

}  // namespace mc
