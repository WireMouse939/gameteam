#pragma once
#include "GameTypes.h"
#include <queue>

// 传入 findMatches 的结果，完成一轮清除、下落和补充，返回实际清除格数。
// 队列按值传入。没有清除时棋盘和随机数状态不变。
// 由控制器负责再次扫描、扣步和计分。
int eliminate(Board& board, std::queue<Pos> cells, std::mt19937& rng);
