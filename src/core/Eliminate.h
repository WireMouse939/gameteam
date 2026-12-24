#pragma once
#include "GameTypes.h"
#include <queue>
#include <vector>

// 传入 findMatches 的结果，完成一轮清除、下落和补充，返回实际清除格数。
// 队列按值传入。没有清除时棋盘和随机数状态不变。
// falls 非空时，先清空旧轨迹，再记录本轮移动和补充的宝石。
// 新宝石的起点行号为 -1、-2、……，只供动画使用。
int eliminate(Board& board, std::queue<Pos> cells, std::mt19937& rng,
              std::vector<GemFall>* falls = nullptr);
