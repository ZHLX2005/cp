#pragma once

#include "noncopyable.h"
#include "Timer.h"
#include "Timestamp.h"
#include <set>
#include <vector>
#include <memory>

class EventLoop;
class Channel;

class TimerQueue : noncopyable {
public:
    using TimerCallback = std::function<void()>;

    explicit TimerQueue(EventLoop* loop);
    ~TimerQueue();

    TimerId addTimer(const TimerCallback& cb, Timestamp when, double interval);
    void cancel(TimerId timerId);

private:
    using Entry = std::pair<Timestamp, Timer*>;
    struct EntryCompare {
        bool operator()(const Entry& lhs, const Entry& rhs) const {
            return lhs.first < rhs.first;
        }
    };
    using TimerList = std::set<Entry, EntryCompare>;

    void addTimerInLoop(Timer* timer);
    void cancelInLoop(TimerId timerId);
    void handleRead();
    std::vector<Timer*> getExpired(Timestamp now);
    void reset(const std::vector<Timer*>& expired, Timestamp now);

    bool insert(Timer* timer);

    EventLoop* loop_;
    const int timerFd_;
    Channel* timerChannel_;
    TimerList timers_;

    std::set<int64_t> activeTimers_;
    bool callingExpiredTimers_ = false;
};
