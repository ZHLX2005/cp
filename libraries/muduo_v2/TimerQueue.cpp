#include "TimerQueue.h"
#include "EventLoop.h"
#include <unistd.h>
#include <sys/timerfd.h>
#include <cstring>

int createTimerfd() {
    int tfd = ::timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    if (tfd < 0) {
        throw std::runtime_error("timerfd_create");
    }
    return tfd;
}

TimerQueue::TimerQueue(EventLoop* loop)
    : loop_(loop),
      timerFd_(createTimerfd()),
      timerChannel_(loop, timerFd_) {
    timerChannel_.setReadCallback([this](Timestamp) { handleRead(); });
    timerChannel_.enableReading();
}

TimerQueue::~TimerQueue() {
    timerChannel_.disableAll();
    timerChannel_.remove();
    ::close(timerFd_);
    for (const auto& entry : timers_) {
        delete entry.second;
    }
}

TimerId TimerQueue::addTimer(Timer::TimerCallback cb, Timestamp when, double interval) {
    Timer* timer = new Timer(std::move(cb), when, interval);
    loop_->runInLoop([this, timer]() { addTimerInLoop(timer); });
    return TimerId(timer, timer->sequence());
}

void TimerQueue::cancel(TimerId timerId) {
    loop_->runInLoop([this, timerId]() { cancelInLoop(timerId); });
}

void TimerQueue::addTimerInLoop(Timer* timer) {
    bool earliest = insert(timer);
    if (earliest) {
        struct itimerspec spec;
        spec.it_value = timer->expiration().toTimeSpec();
        spec.it_interval.tv_sec = 0;
        spec.it_interval.tv_nsec = 0;
        ::timerfd_settime(timerFd_, TFD_TIMER_ABSTIME, &spec, nullptr);
    }
}

void TimerQueue::cancelInLoop(TimerId timerId) {
    Timer* timer = timerId.timer_;
    auto it = activeTimers_.find(ActiveTimer(timer, timer->sequence()));
    if (it != activeTimers_.end()) {
        timers_.erase(Entry(timer->expiration(), timer));
        activeTimers_.erase(it);
        delete timer;
    } else if (callingExpiredTimers_) {
        activeTimers_.insert(ActiveTimer(timer, timer->sequence()));
    }
}

void TimerQueue::handleRead() {
    Timestamp now = Timestamp::now();
    auto expired = getExpired(now);
    callingExpiredTimers_ = true;
    for (const auto& entry : expired) {
        entry.second->run();
    }
    callingExpiredTimers_ = false;
    reset(expired, now);
}

std::vector<TimerQueue::Entry> TimerQueue::getExpired(Timestamp now) {
    TimerQueue::Entry sentry = {now, reinterpret_cast<Timer*>(UINTPTR_MAX)};
    auto it = timers_.lower_bound(sentry);
    std::vector<TimerQueue::Entry> expired;
    std::copy(timers_.begin(), it, std::back_inserter(expired));
    timers_.erase(timers_.begin(), it);
    return expired;
}

void TimerQueue::reset(const std::vector<TimerQueue::Entry>& expired, Timestamp now) {
    for (const auto& entry : expired) {
        ActiveTimer at(entry.second, entry.second->sequence());
        if (activeTimers_.erase(at) == 0 && entry.second->repeat()) {
            entry.second->restart(now);
            insert(entry.second);
        } else {
            delete entry.second;
        }
    }
}

bool TimerQueue::insert(Timer* timer) {
    bool earliest = timers_.empty() || timer->expiration() < timers_.begin()->first;
    timers_.insert(Entry(timer->expiration(), timer));
    activeTimers_.insert(ActiveTimer(timer, timer->sequence()));
    return earliest;
}
