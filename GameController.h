#pragma once

#include "GameTypes.h"
#include <stack>

// 一局游戏由一个控制器管理。创建后先调用 startGame()。
class GameController {
public:
    // 重置分数和步数，清空历史，生成无初始三连且有可行走法的棋盘。
    void startGame();

    // 无效交换或步数耗尽时返回 false，游戏和历史均保持不变。
    // 有效时保存交换前的状态，只扣一步，结算所有连消后返回 true。
    bool playMove(Pos a, Pos b);

    // 恢复上一次有效交换前的状态。没有历史记录时返回 false。
    bool undoLastMove();

    // 给界面读取当前状态，避免复制整个棋盘和随机数生成器。
    const Game& getGame() const {
        return game_;
    }

private:
    Game game_;
    std::stack<Game> history_;  // 与 D 的 using History = std::stack<Game> 兼容
};
