#pragma once

#include <chrono>
#include <cstdint>
#include <compare>
#include <string>

class Timestamp {
public:
    Timestamp() : microSecondsSinceEpoch_(0) {}
    explicit Timestamp(int64_t microSeconds)
        : microSecondsSinceEpoch_(microSeconds) {}

    static Timestamp now() {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        return Timestamp(std::chrono::duration_cast<std::chrono::microseconds>(duration).count());
    }

    static Timestamp invalid() { return Timestamp(); }

    int64_t microSecondsSinceEpoch() const { return microSecondsSinceEpoch_; }
    bool valid() const { return microSecondsSinceEpoch_ > 0; }

    auto operator<=>(const Timestamp& other) const {
        return microSecondsSinceEpoch_ <=> other.microSecondsSinceEpoch_;
    }

    bool operator==(const Timestamp& other) const {
        return microSecondsSinceEpoch_ == other.microSecondsSinceEpoch_;
    }

    std::string toString() const;
    std::string toFormattedString() const;

    struct timespec toTimeSpec() const {
        struct timespec ts;
        ts.tv_sec = static_cast<time_t>(microSecondsSinceEpoch_ / 1000000);
        ts.tv_nsec = static_cast<long>(microSecondsSinceEpoch_ % 1000000) * 1000;
        return ts;
    }

private:
    int64_t microSecondsSinceEpoch_;
};

inline Timestamp addTime(Timestamp timestamp, double seconds) {
    int64_t delta = static_cast<int64_t>(seconds * 1000000);
    return Timestamp(timestamp.microSecondsSinceEpoch() + delta);
}
