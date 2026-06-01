#pragma once

#include "noncopyable.h"
#include "Atomic.h"
#include <mutex>
#include <cstdint>
#include <cmath>
#include <deque>
#include <chrono>

namespace muduo {

class RateLimiter : noncopyable {
public:
    enum class Policy {
        TOKEN_BUCKET,
        LEAKY_BUCKET
    };

    RateLimiter(int64_t rate, int64_t capacity, Policy policy = Policy::TOKEN_BUCKET)
        : rate_(rate),
          capacity_(capacity),
          policy_(policy),
          tokens_(static_cast<double>(capacity)),
          lastUpdateTime_(getCurrentTimeMs()) {}

    bool tryAcquire(int64_t tokens = 1) {
        std::lock_guard<std::mutex> lock(mutex_);

        if (policy_ == Policy::TOKEN_BUCKET) {
            return tokenBucketTryAcquire(tokens);
        } else {
            return leakyBucketTryAcquire(tokens);
        }
    }

    int64_t available() {
        std::lock_guard<std::mutex> lock(mutex_);
        return static_cast<int64_t>(tokens_);
    }

private:
    bool tokenBucketTryAcquire(int64_t tokens) {
        refillTokens();
        if (tokens_ >= static_cast<double>(tokens)) {
            tokens_ -= static_cast<double>(tokens);
            return true;
        }
        return false;
    }

    bool leakyBucketTryAcquire(int64_t tokens) {
        refillTokens();
        if (tokens_ >= static_cast<double>(tokens)) {
            tokens_ -= static_cast<double>(tokens);
            return true;
        }
        return false;
    }

    void refillTokens() {
        int64_t now = getCurrentTimeMs();
        int64_t elapsed = now - lastUpdateTime_;

        if (elapsed <= 0) return;

        double tokensToAdd = (static_cast<double>(elapsed) * static_cast<double>(rate_)) / 1000.0;
        if (tokensToAdd > 0) {
            tokens_ = std::min(static_cast<double>(capacity_), tokens_ + tokensToAdd);
            lastUpdateTime_ = now;
        }
    }

    static int64_t getCurrentTimeMs() {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    }

    int64_t rate_;
    int64_t capacity_;
    Policy policy_;
    double tokens_;
    int64_t lastUpdateTime_;
    std::mutex mutex_;
};

class SlidingWindowRateLimiter : noncopyable {
public:
    SlidingWindowRateLimiter(int64_t maxRequests, int64_t windowSizeMs)
        : maxRequests_(maxRequests),
          windowSizeMs_(windowSizeMs),
          currentCount_(0) {}

    bool tryAcquire() {
        std::lock_guard<std::mutex> lock(mutex_);

        int64_t now = getCurrentTimeMs();
        int64_t windowStart = now - windowSizeMs_;

        while (!timestamps_.empty() && timestamps_.front() < windowStart) {
            timestamps_.pop_front();
        }

        if (static_cast<int64_t>(timestamps_.size()) < maxRequests_) {
            timestamps_.push_back(now);
            return true;
        }
        return false;
    }

    int64_t available() {
        std::lock_guard<std::mutex> lock(mutex_);
        return maxRequests_ - static_cast<int64_t>(timestamps_.size());
    }

private:
    static int64_t getCurrentTimeMs() {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    }

    int64_t maxRequests_;
    int64_t windowSizeMs_;
    std::deque<int64_t> timestamps_;
    int64_t currentCount_;
    std::mutex mutex_;
};

} // namespace muduo
