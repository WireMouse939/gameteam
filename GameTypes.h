#pragma once

#include <array>
#include <random>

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
    std::mt19937 rng{42};  // 固定种子，便于复现测试
};

enum class ActionType { Swap, Undo, Restart, Quit };

// 界面将玩家操作交给主程序，只有 Swap 需要两个坐标。
struct Action {
    ActionType type;
    Pos a{}, b{};
};
