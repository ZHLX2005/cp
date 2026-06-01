#include "Timestamp.h"

Timestamp Timestamp::now() {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    return Timestamp(
        std::chrono::duration_cast<std::chrono::microseconds>(duration).count()
    );
}
