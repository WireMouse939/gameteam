#pragma once
#include "GameTypes.h"
#include <queue>

// 交换后或每轮补充后调用。返回横竖连续至少三颗同色宝石的坐标，
// 按行优先排列，交叉点只入队一次。没有匹配时返回空队列。
std::queue<Pos> findMatches(const Board& board);

// 仅在棋盘填满且无现成匹配时调用。若存在能产生匹配的相邻交换，
// 则返回 true。试走只修改副本。
bool hasValidMove(const Board& board);
