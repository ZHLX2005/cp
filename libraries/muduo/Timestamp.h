#pragma once

#include <chrono>
#include <cstdint>
#include <compare>

class Timestamp {
public:
    Timestamp() : microSecondsSinceEpoch_(0) {}
    explicit Timestamp(int64_t micro) : microSecondsSinceEpoch_(micro) {}

    static Timestamp now();

    int64_t microSecondsSinceEpoch() const { return microSecondsSinceEpoch_; }
    bool valid() const { return microSecondsSinceEpoch_ > 0; }

    auto operator<=>(const Timestamp&) const = default;

private:
    int64_t microSecondsSinceEpoch_;
};
