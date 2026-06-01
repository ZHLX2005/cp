#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include <functional>
#include <atomic>

class Timer : noncopyable {
public:
    using TimerCallback = std::function<void()>;

    Timer(TimerCallback cb, Timestamp when, double interval)
        : callback_(std::move(cb)),
          expiration_(when),
          interval_(interval),
          repeat_(interval > 0),
          sequence_(s_numCreated_.fetch_add(1)) {}

    void run() const { callback_(); }
    Timestamp expiration() const { return expiration_; }
    bool repeat() const { return repeat_; }
    double interval() const { return interval_; }
    int64_t sequence() const { return sequence_; }

    void restart(Timestamp now);

    bool operator<(const Timer& other) const {
        return expiration_ < other.expiration_;
    }

private:
    TimerCallback callback_;
    Timestamp expiration_;
    double interval_;
    bool repeat_;
    int64_t sequence_;

    static std::atomic<int64_t> s_numCreated_;
};

class TimerId {
public:
    TimerId() : timer_(nullptr), sequence_(0) {}
    TimerId(Timer* timer, int64_t seq) : timer_(timer), sequence_(seq) {}

    bool isValid() const { return timer_ != nullptr; }

private:
    friend class TimerQueue;

    Timer* timer_;
    int64_t sequence_;
};
