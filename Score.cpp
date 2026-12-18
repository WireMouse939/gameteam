
#include "Score.h"
#include <limits>

int pointsFor(int count, int round) {
    if (count <= 0 || round <= 0) {
        return 0;
    }

    constexpr int perGem = 10;
    constexpr int limit = std::numeric_limits<int>::max();

    // 乘法前判断，以防整数溢出。
    if (count > limit / (perGem * round)) {
        return limit;
    }

    return count * perGem * round;
}
