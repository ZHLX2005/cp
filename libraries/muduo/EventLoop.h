#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include <vector>
#include <functional>
#include <atomic>
#include <mutex>
#include <thread>

class Channel;
class EPoller;
class TimerQueue;
class Timer;
class TimerId;

class EventLoop : noncopyable {
public:
    using Functor = std::function<void()>;
    using TimerCallback = std::function<void()>;

    EventLoop();
    ~EventLoop();

    void loop();
    void quit();
    void runInLoop(const Functor& cb);
    void queueInLoop(const Functor& cb);

    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);

    TimerId runAt(const Timestamp& time, const TimerCallback& cb);
    TimerId runAfter(double delay, const TimerCallback& cb);
    TimerId runEvery(double interval, const TimerCallback& cb);

    bool isInLoopThread() const { return threadId_ == std::this_thread::get_id(); }
    void assertInLoopThread() const { }

private:
    void wakeup();
    void handleRead();
    void doPendingFunctors();

    std::atomic<bool> looping_;
    std::atomic<bool> quit_;
    const std::thread::id threadId_;
    int wakeupFd_;
    Channel* wakeupChannel_;
    EPoller* poller_;
    TimerQueue* timerQueue_;
    std::vector<Functor> pendingFunctors_;
    std::mutex mutex_;
    bool callingPendingFunctors_ = false;
};
