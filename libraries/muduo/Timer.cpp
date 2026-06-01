#include "Timer.h"

void Timer::restart(Timestamp now) {
    if (repeat_) {
        expiration_ = Timestamp(static_cast<int64_t>(
            now.microSecondsSinceEpoch() + interval_ * 1000000));
    } else {
        expiration_ = Timestamp();
    }
}
