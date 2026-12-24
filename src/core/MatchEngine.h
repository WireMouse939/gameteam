#pragma once
#include "GameTypes.h"
#include <queue>
#include <random>

// 交换后或每轮补充后调用。返回横竖连续至少三颗同色宝石的坐标，
// 按行优先排列，交叉点只入队一次。没有匹配时返回空队列。
std::queue<Pos> findMatches(const Board& board);

// 在填满且无现成匹配的棋盘上，推荐首轮消除格数最多的交换。
// 并列时按行优先、先右后下。firstCount 非空时写入首轮去重后的格数。
// 无解返回 false，保留原来的 a、b，并将非空的 firstCount 置零。
bool findHint(const Board& board, Pos& a, Pos& b, int* firstCount = nullptr);

// 与 findHint 使用同一套规则，找到第一组合法交换就返回 true。
bool hasValidMove(const Board& board);

// 对填满且稳定的无解棋盘最多洗牌 100 次，保留各色数量。
// 仅当新棋盘无现成三连且有合法走法时写回。失败时棋盘不变，rng 可能已推进。
bool reshuffleBoard(Board& board, std::mt19937& rng);
