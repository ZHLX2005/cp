#include "TimerQueue.h"
#include "EventLoop.h"
#include "Channel.h"
#include <unistd.h>
#include <sys/timerfd.h>

TimerQueue::TimerQueue(EventLoop* loop)
    : loop_(loop), timerFd_(timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC)),
      timerChannel_(new Channel(loop, timerFd_)) {
    timerChannel_->setReadCallback([this]() { handleRead(); });
    timerChannel_->enableReading();
}

TimerQueue::~TimerQueue() {
    delete timerChannel_;
    close(timerFd_);
}

TimerId TimerQueue::addTimer(const TimerCallback& cb, Timestamp when, double interval) {
    Timer* timer = new Timer(cb, when, interval);
    loop_->runInLoop([this, timer]() { addTimerInLoop(timer); });
    return TimerId(timer, 0);
}

void TimerQueue::cancel(TimerId timerId) {
    loop_->runInLoop([this, timerId]() { cancelInLoop(timerId); });
}

void TimerQueue::addTimerInLoop(Timer* timer) {
    insert(timer);
    struct itimerspec spec;
    spec.it_value = {0, 0};
    spec.it_interval = {0, 0};
    timerfd_settime(timerFd_, TFD_TIMER_ABSTIME, &spec, nullptr);
}

void TimerQueue::cancelInLoop(TimerId timerId) {
    activeTimers_.erase(timerId.sequence());
}

void TimerQueue::handleRead() {
    Timestamp now = Timestamp::now();
    auto expired = getExpired(now);
    callingExpiredTimers_ = true;
    for (auto timer : expired) {
        timer->run();
    }
    callingExpiredTimers_ = false;
    reset(expired, now);
}

std::vector<Timer*> TimerQueue::getExpired(Timestamp now) {
    std::vector<Timer*> expired;
    Entry sentry = {now, reinterpret_cast<Timer*>(UINTPTR_MAX)};
    auto it = timers_.lower_bound(sentry);
    for (auto i = timers_.begin(); i != it; ++i) {
        expired.push_back(i->second);
    }
    return expired;
}

void TimerQueue::reset(const std::vector<Timer*>& expired, Timestamp now) {
    for (auto timer : expired) {
        if (timer->repeat()) {
            timer->restart(now);
            insert(timer);
        } else {
            delete timer;
        }
    }
}

bool TimerQueue::insert(Timer* timer) {
    bool earliest = timers_.empty() || timer->expiration() < timers_.begin()->first;
    timers_.insert({timer->expiration(), timer});
    return earliest;
}
