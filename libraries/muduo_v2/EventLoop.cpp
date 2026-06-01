#include "EventLoop.h"
#include "EPoller.h"
#include "Channel.h"
#include <sys/eventfd.h>
#include <cstdio>
#include <cstring>

namespace {
__thread EventLoop* t_loopInThisThread = nullptr;

int createEventfd() {
    int evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (evtfd < 0) {
        throw std::runtime_error("eventfd create failed");
    }
    return evtfd;
}
}

EventLoop::EventLoop()
    : looping_(false),
      quit_(false),
      eventHandling_(false),
      threadId_(std::this_thread::get_id()),
      wakeupFd_(createEventfd()),
      wakeupChannel_(this, wakeupFd_),
      poller_(new EPoller(this)),
      timers_(this) {
    if (t_loopInThisThread) {
        // log fatal
    } else {
        t_loopInThisThread = this;
    }
    wakeupChannel_.setReadCallback([this](Timestamp) { handleRead(); });
    wakeupChannel_.enableReading();
}

EventLoop::~EventLoop() {
    wakeupChannel_.disableAll();
    wakeupChannel_.remove();
    ::close(wakeupFd_);
    t_loopInThisThread = nullptr;
}

void EventLoop::loop() {
    looping_ = true;
    quit_ = false;

    while (!quit_) {
        ChannelList activeChannels;
        pollReturnTime_ = poller_->poll(1000, &activeChannels);
        ++iteration_;
        eventHandling_ = true;
        for (Channel* ch : activeChannels) {
            ch->handleEvent(pollReturnTime_);
        }
        eventHandling_ = false;
        doPendingFunctors();
    }
    looping_ = false;
}

void EventLoop::quit() {
    quit_ = true;
    if (!isInLoopThread()) {
        uint64_t one = 1;
        ssize_t n = ::write(wakeupFd_, &one, sizeof(one));
        (void)n;
    }
}

void EventLoop::runInLoop(Functor cb) {
    if (isInLoopThread()) {
        cb();
    } else {
        queueInLoop(std::move(cb));
    }
}

void EventLoop::queueInLoop(Functor cb) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pendingFunctors_.push_back(std::move(cb));
    }
    if (!isInLoopThread() || callingPendingFunctors_) {
        uint64_t one = 1;
        ssize_t n = ::write(wakeupFd_, &one, sizeof(one));
        (void)n;
    }
}

void EventLoop::wakeup() {
    uint64_t one = 1;
    ssize_t n = ::write(wakeupFd_, &one, sizeof(one));
    (void)n;
}

void EventLoop::handleRead() {
    uint64_t one = 1;
    ssize_t n = ::read(wakeupFd_, &one, sizeof(one));
    (void)n;
}

void EventLoop::doPendingFunctors() {
    callingPendingFunctors_ = true;
    std::vector<Functor> functors;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        functors.swap(pendingFunctors_);
    }
    for (const Functor& functor : functors) {
        functor();
    }
    callingPendingFunctors_ = false;
}

void EventLoop::updateChannel(Channel* channel) {
    poller_->updateChannel(channel);
}

void EventLoop::removeChannel(Channel* channel) {
    poller_->removeChannel(channel);
}

bool EventLoop::hasChannel(Channel* channel) {
    return poller_->hasChannel(channel);
}

TimerId EventLoop::runAt(Timestamp time, Timer::TimerCallback cb) {
    return timers_.addTimer(std::move(cb), time, 0.0);
}

TimerId EventLoop::runAfter(double delay, Timer::TimerCallback cb) {
    Timestamp time(addTime(Timestamp::now(), delay));
    return timers_.addTimer(std::move(cb), time, 0.0);
}

TimerId EventLoop::runEvery(double interval, Timer::TimerCallback cb) {
    Timestamp time(addTime(Timestamp::now(), interval));
    return timers_.addTimer(std::move(cb), time, interval);
}

void EventLoop::cancel(TimerId timerId) {
    timers_.cancel(timerId);
}

void EventLoop::abortNotInLoopThread() const {
    fprintf(stderr, "EventLoop::abortNotInLoopThread - was called from a different thread\n");
    std::terminate();
}
