#pragma once

#include <atomic>

namespace muduo {

template<typename T>
class AtomicInteger {
public:
    AtomicInteger() : value_(0) {}

    T get() {
        return value_.load(std::memory_order_relaxed);
    }

    T getRelaxed() {
        return value_.load(std::memory_order_relaxed);
    }

    T getAcquire() {
        return value_.load(std::memory_order_acquire);
    }

    void set(T val) {
        value_.store(val, std::memory_order_relaxed);
    }

    void setRelease(T val) {
        value_.store(val, std::memory_order_release);
    }

    T fetchAdd(T val) {
        return value_.fetch_add(val, std::memory_order_relaxed);
    }

    T fetchSub(T val) {
        return value_.fetch_sub(val, std::memory_order_relaxed);
    }

    T incrementAndGet() {
        return fetchAdd(1) + 1;
    }

    T decrementAndGet() {
        return fetchSub(1) - 1;
    }

    T addAndGet(T val) {
        return fetchAdd(val) + val;
    }

    bool compareAndSet(T expected, T desired) {
        return value_.compare_exchange_strong(expected, desired,
            std::memory_order_acq_rel, std::memory_order_acquire);
    }

    T getAndSet(T val) {
        return value_.exchange(val, std::memory_order_acq_rel);
    }

private:
    std::atomic<T> value_;
};

using AtomicInt32 = AtomicInteger<int32_t>;
using AtomicInt64 = AtomicInteger<int64_t>;
using AtomicUInt32 = AtomicInteger<uint32_t>;
using AtomicUInt64 = AtomicInteger<uint64_t>;

} // namespace muduo
