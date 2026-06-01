#pragma once

#include "noncopyable.h"
#include "Channel.h"
#include <functional>
#include <map>
#include <set>
#include <vector>
#include <unordered_map>

namespace muduo {

using TimerId = uint64_t;

class TimerWheel {
public:
    using TimerCallback = std::function<void()>;

    TimerWheel(EventLoop* loop, int ticksPerWheel = 60, int tickMs = 1000);
    ~TimerWheel();

    TimerId addTimer(TimerCallback cb, uint32_t timeoutMs);
    void cancelTimer(TimerId id);
    void tick();

private:
    struct TimerEntry {
        TimerId id;
        uint64_t expireTime;
        TimerCallback callback;
    };

    int ticksPerWheel_;
    int tickMs_;
    EventLoop* loop_;
    int currentTick_ = 0;
    TimerId nextTimerId_ = 1;

    std::vector<std::vector<TimerEntry>> wheel_;
    std::unordered_map<TimerId, std::pair<size_t, size_t>> timerLocations_;
    std::map<uint64_t, TimerId> pendingTimers_;

    uint64_t getCurrentTimeMs();
    size_t calculateWheelIndex(uint64_t expireTime);
    void insertTimer(TimerEntry entry, uint64_t expireTime);
};

inline TimerWheel::TimerWheel(EventLoop* loop, int ticksPerWheel, int tickMs)
    : ticksPerWheel_(ticksPerWheel),
      tickMs_(tickMs),
      loop_(loop),
      wheel_(ticksPerWheel) {
}

inline TimerWheel::~TimerWheel() {
}

inline uint64_t TimerWheel::getCurrentTimeMs() {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}

inline size_t TimerWheel::calculateWheelIndex(uint64_t expireTime) {
    uint64_t currentTime = getCurrentTimeMs();
    uint64_t diff = expireTime - currentTime;
    size_t ticks = static_cast<size_t>(diff / tickMs_);
    return (currentTick_ + ticks) % ticksPerWheel_;
}

inline TimerId TimerWheel::addTimer(TimerCallback cb, uint32_t timeoutMs) {
    TimerId id = nextTimerId_++;
    uint64_t expireTime = getCurrentTimeMs() + timeoutMs;

    TimerEntry entry;
    entry.id = id;
    entry.expireTime = expireTime;
    entry.callback = std::move(cb);

    insertTimer(entry, expireTime);
    return id;
}

inline void TimerWheel::insertTimer(TimerEntry entry, uint64_t expireTime) {
    size_t wheelIndex = calculateWheelIndex(expireTime);
    wheel_[wheelIndex].push_back(entry);
    timerLocations_[entry.id] = {wheelIndex, wheel_[wheelIndex].size() - 1};
    pendingTimers_[expireTime] = entry.id;
}

inline void TimerWheel::cancelTimer(TimerId id) {
    auto it = timerLocations_.find(id);
    if (it != timerLocations_.end()) {
        size_t wheelIndex = it->second.first;
        size_t entryIndex = it->second.second;
        if (entryIndex < wheel_[wheelIndex].size()) {
            wheel_[wheelIndex][entryIndex].callback = nullptr;
        }
        timerLocations_.erase(it);
    }
}

inline void TimerWheel::tick() {
    size_t index = currentTick_;
    auto& bucket = wheel_[index];

    for (auto& entry : bucket) {
        if (entry.callback) {
            entry.callback();
        }
        timerLocations_.erase(entry.id);
    }
    bucket.clear();

    uint64_t currentTime = getCurrentTimeMs();
    auto it = pendingTimers_.begin();
    while (it != pendingTimers_.end()) {
        if (it->first <= currentTime) {
            it = pendingTimers_.erase(it);
        } else {
            ++it;
        }
    }

    currentTick_ = (currentTick_ + 1) % ticksPerWheel_;
}

} // namespace muduo
