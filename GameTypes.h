#pragma once

#include <array>
#include <random>
#include <vector>

constexpr int N = 6;              // 棋盘有 N 行、N 列
constexpr int ColorCount = 5;     // 宝石颜色数
constexpr int InitialMoves = 30;  // 每局初始步数

// 坐标从 0 开始，先行后列，左上角为 (0, 0)。
struct Pos {
    int row;
    int col;
};

// board[row][col]：0 为空格，1～5 依次为红、绿、黄、紫、蓝。
using Board = std::array<std::array<int, N>, N>;

// 一局游戏的完整状态。撤销时也要恢复随机数生成器的状态。
struct Game {
    Board board{};
    int score = 0;
    int movesLeft = InitialMoves;
    std::mt19937 rng;  // 开局、消除补充和无解重排共用，撤销时随棋盘恢复
    int initialMoves = InitialMoves;  // 本局初始步数，扣步时保持不变
};

// 新补充的宝石从棋盘上方落下，from.row 可以为负数，仅用于动画。
struct GemFall {
    Pos from;
    Pos to;
    int color;
};

// 一次交换可能触发多轮消除，每轮对应一条动画记录。
struct CascadeRound {
    Board before{};
    Board after{};
    std::vector<Pos> removed;    // 本轮消除的格子，交叉点只记录一次
    std::vector<GemFall> falls;  // 下落和补充轨迹
    int points = 0;              // 本轮新增分数
};

enum class ActionType { Swap, Undo, Restart, Quit, Hint, ChangeMode };

// 界面将玩家操作交给主程序，只有 Swap 需要两个坐标。
struct Action {
    ActionType type;
    Pos a{}, b{};
};
