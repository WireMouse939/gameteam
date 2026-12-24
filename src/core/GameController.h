#pragma once

#include "GameTypes.h"
#include "History.h"

// 一局游戏由一个控制器管理。创建后先调用 startGame()。
class GameController {
public:
    GameController() = default;

    // 自动测试可指定初始种子，让多局连续使用同一条可复现的随机序列。
    explicit GameController(std::mt19937::result_type seed) : replaySequence_(true) {
        game_.rng.seed(seed);
    }

    // 重置分数和步数，清空历史，生成无初始三连且有可行走法的棋盘。
    void startGame(int moves = InitialMoves);

    // 无效交换或步数耗尽时返回 false，游戏和历史均保持不变。
    // 有效时保存交换前的状态，只扣一步，结算所有连消后返回 true。
    bool playMove(Pos a, Pos b);

    // 查询首轮消除格数最多的走法。已结束或无解时返回 false。
    bool getHint(Pos& a, Pos& b) const;

    // 恢复上一次有效交换前的状态。没有历史记录时返回 false。
    bool undoLastMove();

    // 给界面读取当前状态，避免复制整个棋盘和随机数生成器。
    const Game& getGame() const {
        return game_;
    }

    // 按消除顺序读取最近一次交换的动画记录。
    const std::vector<CascadeRound>& getLastRounds() const {
        return lastRounds_;
    }

private:
    bool replaySequence_ = false;
    Game game_;
    History history_;  // 用链式栈保存有效交换前的游戏状态
    std::vector<CascadeRound> lastRounds_;
};
