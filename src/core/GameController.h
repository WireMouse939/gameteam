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

    // 菜单选档和控制器开局共用同一套步数规则。
    static constexpr bool isValidMode(int moves) {
        return moves == 20 || moves == 30 || moves == 40;
    }

    // 非法档位保持原局不变。合法开局重置分数、统计和历史，生成可玩棋盘。
    void startGame(int moves = InitialMoves);

    // 无效交换或步数耗尽时返回 false，游戏和历史均保持不变。
    // 有效时保存交换前的状态，只扣一步，结算所有连消后返回 true。
    bool playMove(Pos a, Pos b);

    // 可选输出首轮消除格数。失败时保留坐标，格数置零。
    bool getHint(Pos& a, Pos& b, int* firstCount = nullptr) const;

    // 上一步是否因无解更换了棋盘。最后一轮的 after 仍为重排前的棋盘。
    bool wasReshuffled() const {
        return reshuffled_;
    }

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
    bool reshuffled_ = false;
    Game game_;
    History history_;  // 用链式栈保存有效交换前的游戏状态
    std::vector<CascadeRound> lastRounds_;
};
