#pragma once
#include "GameTypes.h"
#include <queue>

// 交换后或每轮补充后调用。返回横竖连续至少三颗同色宝石的坐标，
// 按行优先排列，交叉点只入队一次。没有匹配时返回空队列。
std::queue<Pos> findMatches(const Board& board);

// 在填满且无现成匹配的棋盘上，推荐首轮消除格数最多的交换。
// 同分按行优先、先右后下。无解返回 false，保留原来的 a、b。
bool findHint(const Board& board, Pos& a, Pos& b);

// 与 findHint 使用同一套规则，只判断是否有合法走法。
bool hasValidMove(const Board& board);
