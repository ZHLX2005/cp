#pragma once

#include "noncopyable.h"
#include <functional>
#include <thread>
#include <string>
#include <atomic>
#include <condition_variable>

namespace muduo {

class Thread : noncopyable {
public:
    using ThreadFunc = std::function<void()>;

    explicit Thread(ThreadFunc func, const std::string& name = std::string());
    ~Thread();

    void start();
    void join();

    bool started() const { return started_; }
    pid_t tid() const { return tid_; }
    const std::string& name() const { return name_; }

private:
    void setDefaultName();

    ThreadFunc func_;
    std::string name_;
    std::thread thread_;
    pid_t tid_ = 0;
    std::atomic<bool> started_;
    std::atomic<bool> joined_;
};

class CountDownLatch : noncopyable {
public:
    explicit CountDownLatch(int count);

    void wait();
    void countDown();
    int getCount() const;

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    int count_;
};

class MutexLock : noncopyable {
public:
    MutexLock() { pthread_mutex_init(&mutex_, nullptr); }
    ~MutexLock() { pthread_mutex_destroy(&mutex_); }

    void lock() { pthread_mutex_lock(&mutex_); }
    void unlock() { pthread_mutex_unlock(&mutex_); }
    pthread_mutex_t* getPthreadMutex() { return &mutex_; }

private:
    pthread_mutex_t mutex_;
};

class MutexLockGuard : noncopyable {
public:
    explicit MutexLockGuard(MutexLock& mutex) : mutex_(mutex) {
        mutex_.lock();
    }
    ~MutexLockGuard() { mutex_.unlock(); }

private:
    MutexLock& mutex_;
};

} // namespace muduo
