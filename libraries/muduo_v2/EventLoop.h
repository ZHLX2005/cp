#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include "TimerQueue.h"
#include <vector>
#include <functional>
#include <atomic>
#include <mutex>
#include <thread>

class Channel;
class EPoller;

class EventLoop : noncopyable {
public:
    using Functor = std::function<void()>;

    EventLoop();
    ~EventLoop();

    void loop();
    void quit();

    Timestamp pollReturnTime() const { return pollReturnTime_; }
    int64_t iteration() const { return iteration_; }

    void runInLoop(Functor cb);
    void queueInLoop(Functor cb);

    void wakeup();
    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);
    bool hasChannel(Channel* channel);

    TimerId runAt(Timestamp time, Timer::TimerCallback cb);
    TimerId runAfter(double delay, Timer::TimerCallback cb);
    TimerId runEvery(double interval, Timer::TimerCallback cb);
    void cancel(TimerId timerId);

    bool isInLoopThread() const { return threadId_ == std::this_thread::get_id(); }
    void assertInLoopThread() const {
        if (!isInLoopThread()) {
            abortNotInLoopThread();
        }
    }

    bool eventHandling() const { return eventHandling_; }
    bool callingPendingFunctors() const { return callingPendingFunctors_; }

private:
    void abortNotInLoopThread() const;
    void handleRead();
    void doPendingFunctors();

    using ChannelList = std::vector<Channel*>;

    std::atomic<bool> looping_;
    std::atomic<bool> quit_;
    bool eventHandling_ = false;
    Timestamp pollReturnTime_;
    int64_t iteration_ = 0;
    const std::thread::id threadId_;

    int wakeupFd_;
    Channel wakeupChannel_;
    EPoller* poller_;
    TimerQueue timers_;
    std::vector<Functor> pendingFunctors_;
    std::mutex mutex_;
    bool callingPendingFunctors_ = false;
};
