#include "ThreadPool.h"
#include "EventLoop.h"
#include <cstdio>

EventLoopThread::EventLoopThread(const ThreadInitCallback& cb, const std::string& name)
    : callback_(cb), name_(name) {}

EventLoopThread::~EventLoopThread() {
    if (loop_ != nullptr) {
        loop_->quit();
    }
    if (thread_.joinable()) {
        thread_.join();
    }
}

EventLoop* EventLoopThread::startLoop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (thread_.joinable()) {
            return loop_;
        }
        thread_ = std::thread([this]() { threadFunc(); });
    }
    {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return loop_ != nullptr; });
    }
    return loop_;
}

void EventLoopThread::threadFunc() {
    EventLoop loop;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        loop_ = &loop;
        cv_.notify_one();
    }
    if (callback_) {
        callback_(&loop);
    }
    loop.loop();
}

ThreadPool::ThreadPool(EventLoop* baseLoop, const std::string& name)
    : baseLoop_(baseLoop), name_(name), numThreads_(0) {}

ThreadPool::~ThreadPool() {
    for (auto& thread : threads_) {
        thread.reset();
    }
}

void ThreadPool::start(const ThreadInitCallback& initCallback) {
    started_ = true;
    for (int i = 0; i < numThreads_; ++i) {
        std::string name = name_ + std::to_string(i);
        std::unique_ptr<EventLoopThread> thread = std::make_unique<EventLoopThread>(initCallback, name);
        loops_.push_back(thread->startLoop());
        threads_.push_back(std::move(thread));
    }
    if (numThreads_ == 0 && initCallback) {
        initCallback(baseLoop_);
    }
}

EventLoop* ThreadPool::getNextLoop() {
    EventLoop* loop = baseLoop_;
    if (!loops_.empty()) {
        loop = loops_[next_];
        ++next_;
        if (static_cast<size_t>(next_) >= loops_.size()) {
            next_ = 0;
        }
    }
    return loop;
}

EventLoop* ThreadPool::getLoopForHash(size_t hashCode) {
    EventLoop* loop = baseLoop_;
    if (!loops_.empty()) {
        loop = loops_[hashCode % loops_.size()];
    }
    return loop;
}

std::vector<EventLoop*> ThreadPool::getAllLoops() {
    std::vector<EventLoop*> result;
    result.push_back(baseLoop_);
    for (auto loop : loops_) {
        result.push_back(loop);
    }
    return result;
}
