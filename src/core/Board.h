#pragma once

#include "GameTypes.h"

// 填满棋盘，避免开局出现横向或纵向三连。
// 生成后由游戏控制器调用 hasValidMove 检查是否存在可行操作。
void fillBoard(Board& board, std::mt19937& rng);

// 只交换棋盘内上下或左右相邻的两格。失败时返回 false，棋盘不变。
// 返回 true 表示已交换，能否消除由匹配模块判断。
bool swapAdjacent(Board& board, Pos a, Pos b);
