#pragma once
#include "GameTypes.h"

// count 为当前轮实际消除格数，round 从 1 开始。
// 返回本轮增加的分数。
int pointsFor(int count, int round);

// 累计非负分数，饱和于 INT_MAX。
int addScore(int current, int delta);
