#pragma once

#include "noncopyable.h"
#include "EventLoop.h"
#include <vector>
#include <thread>
#include <functional>
#include <queue>
#include <mutex>
#include <condition_variable>

class EventLoop;
class Thread;

class ThreadPool : noncopyable {
public:
    using ThreadInitCallback = std::function<void(int)>;

    ThreadPool(EventLoop* baseLoop, int numThreads);
    ~ThreadPool();

    void setInitCallback(const ThreadInitCallback& cb) { initCallback_ = cb; }
    void start();
    EventLoop* getNextLoop();

private:
    void runInThread(int num);

    EventLoop* baseLoop_;
    int numThreads_;
    int next_ = 0;
    bool started_ = false;
    std::vector<std::thread> threads_;
    std::vector<EventLoop*> loops_;
    ThreadInitCallback initCallback_;

    std::queue<std::function<void()>> tasks_;
    std::mutex mutex_;
    std::condition_variable cv_;
};
