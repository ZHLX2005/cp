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
class EventLoopThread;

class EventLoopThread : noncopyable {
public:
    using ThreadInitCallback = std::function<void(EventLoop*)>;

    EventLoopThread(const ThreadInitCallback& cb = ThreadInitCallback(),
                    const std::string& name = std::string());
    ~EventLoopThread();

    EventLoop* startLoop();

private:
    void threadFunc();

    EventLoop* loop_ = nullptr;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
    ThreadInitCallback callback_;
    std::string name_;
};

class ThreadPool : noncopyable {
public:
    using ThreadInitCallback = std::function<void(EventLoop*)>;

    ThreadPool(EventLoop* baseLoop, const std::string& name = std::string());
    ~ThreadPool();

    void setThreadInitCallback(const ThreadInitCallback& cb) { initCallback_ = cb; }
    void setNumThreads(int numThreads) { numThreads_ = numThreads; }
    const std::string& name() const { return name_; }

    void start(const ThreadInitCallback& initCallback = ThreadInitCallback());
    EventLoop* getNextLoop();
    EventLoop* getLoopForHash(size_t hashCode);

    std::vector<EventLoop*> getAllLoops();

private:
    EventLoop* baseLoop_;
    std::string name_;
    int numThreads_;
    int next_ = 0;
    bool started_ = false;

    std::vector<EventLoop*> loops_;
    std::vector<std::unique_ptr<EventLoopThread>> threads_;
    ThreadInitCallback initCallback_;

    std::queue<std::function<void()>> tasks_;
    std::mutex mutex_;
    std::condition_variable cv_;
};
