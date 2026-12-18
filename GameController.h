#pragma once

#include "GameTypes.h"

// 重置分数和剩余步数，生成没有初始三连且至少有一种有效走法的棋盘。
void startGame(Game& game);

// 处理一次交换。无效或步数已用完时返回 false，游戏状态保持不变。
// 有效时只扣一步，完成所有连锁消除和计分后返回 true。
bool playMove(Game& game, Pos a, Pos b);
