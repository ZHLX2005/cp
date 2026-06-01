#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include <functional>

class Timer {
public:
    using TimerCallback = std::function<void()>;

    Timer(const TimerCallback& cb, Timestamp when, double interval)
        : callback_(cb), expiration_(when), interval_(interval), repeat_(interval > 0) {}

    void run() const { callback_(); }
    Timestamp expiration() const { return expiration_; }
    bool repeat() const { return repeat_; }
    void restart(Timestamp now);

private:
    TimerCallback callback_;
    Timestamp expiration_;
    double interval_;
    bool repeat_;
};

class TimerId {
public:
    TimerId() : timer_(nullptr), sequence_(0) {}
    TimerId(Timer* t, int64_t s) : timer_(t), sequence_(s) {}

    Timer* timer() const { return timer_; }
    int64_t sequence() const { return sequence_; }

private:
    Timer* timer_;
    int64_t sequence_;
};
