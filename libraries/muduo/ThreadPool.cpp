#include "ThreadPool.h"
#include "EventLoop.h"
#include <iostream>

ThreadPool::ThreadPool(EventLoop* baseLoop, int numThreads)
    : baseLoop_(baseLoop), numThreads_(numThreads) {}

ThreadPool::~ThreadPool() {
    for (auto& t : threads_) {
        t.join();
    }
    for (auto loop : loops_) {
        delete loop;
    }
}

void ThreadPool::start() {
    started_ = true;
    for (int i = 0; i < numThreads_; ++i) {
        threads_.emplace_back([this, i]() { runInThread(i); });
    }
}

void ThreadPool::runInThread(int num) {
    EventLoop loop;
    if (initCallback_) {
        initCallback_(num);
    }
    loops_.push_back(&loop);
    loop.loop();
}

EventLoop* ThreadPool::getNextLoop() {
    if (numThreads_ == 0) return baseLoop_;
    EventLoop* loop = baseLoop_;
    if (!loops_.empty()) {
        loop = loops_[next_++ % numThreads_];
    }
    return loop;
}
