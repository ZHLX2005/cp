#include "EventLoop.h"
#include "EPoller.h"
#include "Channel.h"
#include "TimerQueue.h"
#include <sys/eventfd.h>
#include <iostream>

EventLoop::EventLoop()
    : looping_(false), quit_(false),
      threadId_(std::this_thread::get_id()),
      wakeupFd_(eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC)),
      wakeupChannel_(new Channel(this, wakeupFd_)),
      poller_(new EPoller()),
      timerQueue_(new TimerQueue(this)) {
    wakeupChannel_->setReadCallback([this]() { handleRead(); });
    wakeupChannel_->enableReading();
}

EventLoop::~EventLoop() {
    delete wakeupChannel_;
    delete timerQueue_;
    delete poller_;
    close(wakeupFd_);
}

void EventLoop::loop() {
    looping_ = true;
    quit_ = false;
    std::vector<Channel*> activeChannels;

    while (!quit_) {
        activeChannels.clear();
        poller_->poll(1000, &activeChannels);

        for (auto ch : activeChannels) {
            ch->handleEvent();
        }

        doPendingFunctors();
    }
    looping_ = false;
}

void EventLoop::quit() {
    quit_ = true;
    if (!isInLoopThread()) {
        uint64_t one = 1;
        write(wakeupFd_, &one, sizeof(one));
    }
}

void EventLoop::runInLoop(const Functor& cb) {
    if (isInLoopThread()) {
        cb();
    } else {
        queueInLoop(cb);
    }
}

void EventLoop::queueInLoop(const Functor& cb) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pendingFunctors_.push_back(cb);
    }
    if (!isInLoopThread() || callingPendingFunctors_) {
        wakeup();
    }
}

void EventLoop::wakeup() {
    uint64_t one = 1;
    write(wakeupFd_, &one, sizeof(one));
}

void EventLoop::handleRead() {
    uint64_t one = 1;
    read(wakeupFd_, &one, sizeof(one));
}

void EventLoop::doPendingFunctors() {
    callingPendingFunctors_ = true;
    std::vector<Functor> functors;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        functors.swap(pendingFunctors_);
    }
    for (auto& f : functors) {
        f();
    }
    callingPendingFunctors_ = false;
}

void EventLoop::updateChannel(Channel* channel) {
    poller_->updateChannel(channel);
}

void EventLoop::removeChannel(Channel* channel) {
    poller_->removeChannel(channel);
}

TimerId EventLoop::runAt(const Timestamp& time, const TimerCallback& cb) {
    return timerQueue_->addTimer(cb, time, 0);
}

TimerId EventLoop::runAfter(double delay, const TimerCallback& cb) {
    Timestamp when(Timestamp::now().microSecondsSinceEpoch() +
                   static_cast<int64_t>(delay * 1000000));
    return timerQueue_->addTimer(cb, when, 0);
}

TimerId EventLoop::runEvery(double interval, const TimerCallback& cb) {
    Timestamp when(Timestamp::now().microSecondsSinceEpoch() +
                   static_cast<int64_t>(interval * 1000000));
    return timerQueue_->addTimer(cb, when, interval);
}
