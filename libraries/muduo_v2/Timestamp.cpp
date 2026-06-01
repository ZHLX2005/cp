#include "Timestamp.h"
#include <ctime>
#include <cstdio>

std::string Timestamp::toString() const {
    char buf[32];
    int64_t seconds = microSecondsSinceEpoch_ / 1000000;
    int64_t microseconds = microSecondsSinceEpoch_ % 1000000;
    snprintf(buf, sizeof(buf), "%lld.%06lld",
             static_cast<long long>(seconds),
             static_cast<long long>(microseconds));
    return buf;
}

std::string Timestamp::toFormattedString() const {
    char buf[64];
    time_t seconds = static_cast<time_t>(microSecondsSinceEpoch_ / 1000000);
    int microseconds = static_cast<int>(microSecondsSinceEpoch_ % 1000000);
    struct tm tmTime;
    gmtime_r(&seconds, &tmTime);
    snprintf(buf, sizeof(buf), "%4d-%02d-%02d %02d:%02d:%02d.%06d",
             tmTime.tm_year + 1900, tmTime.tm_mon + 1, tmTime.tm_mday,
             tmTime.tm_hour, tmTime.tm_min, tmTime.tm_sec,
             microseconds);
    return buf;
}
