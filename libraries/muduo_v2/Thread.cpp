#include "Thread.h"
#include <sys/syscall.h>
#include <unistd.h>
#include <cstdio>

namespace muduo {

pid_t getTid() {
    return static_cast<pid_t>(::syscall(SYS_gettid));
}

Thread::Thread(ThreadFunc func, const std::string& name)
    : func_(std::move(func)),
      name_(name),
      started_(false),
      joined_(false) {
    setDefaultName();
}

Thread::~Thread() {
    if (started_ && !joined_) {
        thread_.detach();
    }
}

void Thread::setDefaultName() {
    if (name_.empty()) {
        char buf[32];
        snprintf(buf, sizeof(buf), "Thread-%d", getTid());
        name_ = buf;
    }
}

void Thread::start() {
    started_ = true;
    thread_ = std::thread([this]() {
        tid_ = getTid();
        func_();
    });
}

void Thread::join() {
    if (thread_.joinable()) {
        thread_.join();
        joined_ = true;
    }
}

CountDownLatch::CountDownLatch(int count)
    : mutex_(), cv_(), count_(count) {}

void CountDownLatch::wait() {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this]() { return count_ == 0; });
}

void CountDownLatch::countDown() {
    std::lock_guard<std::mutex> lock(mutex_);
    --count_;
    if (count_ == 0) {
        cv_.notify_all();
    }
}

int CountDownLatch::getCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return count_;
}

} // namespace muduo
