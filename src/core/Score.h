#pragma once
#include "GameTypes.h"

// count 为当前轮实际消除格数，round 从 1 开始。
// 返回本轮增加的分数。
int pointsFor(int count, int round);
