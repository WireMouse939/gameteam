#include "GameController.h"
#include "Board.h"
#include "MatchEngine.h"
#include "Eliminate.h"
#include "Score.h"
#include <algorithm>
#include <limits>

// D 的 addScore 接入前，先保证总分和单步合计不会溢出。
static int accumulatePoints(int current, int points) {
    const int limit = std::numeric_limits<int>::max();
    return points > limit - current ? limit : current + points;
}

// 开局和局中无解时都需要新棋盘。这里只换棋盘，保留分数和步数。
static void generatePlayableBoard(Game& game) {
    do {
        fillBoard(game.board, game.rng);
    } while (!hasValidMove(game.board));
}

void GameController::startGame(int moves) {
    if (!isValidMode(moves)) return;

    // 正式游戏每局重新取种子，局内每次补充宝石时继续使用本局的生成器。
    if (!replaySequence_) {
        game_.rng.seed(std::random_device{}());
    }
    clearHistory(history_);
    lastRounds_.clear();
    reshuffled_ = false;
    game_.stats = {};
    game_.score = 0;
    game_.initialMoves = moves;
    game_.movesLeft = moves;
    generatePlayableBoard(game_);
}

bool GameController::getHint(Pos& a, Pos& b, int* firstCount) const {
    if (firstCount) *firstCount = 0;
    if (game_.movesLeft <= 0 || !findHint(game_.board, a, b)) return false;

    // B 的 findHint 支持输出格数后，可直接传入 firstCount。
    if (firstCount) {
        Board trial = game_.board;
        swapAdjacent(trial, a, b);
        *firstCount = static_cast<int>(findMatches(trial).size());
    }
    return true;
}

bool GameController::playMove(Pos a, Pos b) {
    // 即使本次交换无效，也不能重播上一次的动画。
    lastRounds_.clear();
    reshuffled_ = false;
    if (game_.movesLeft <= 0) return false;

    // 先在副本上处理整回合，无效交换不会改变当前游戏或历史记录。
    Game next = game_;
    if (!swapAdjacent(next.board, a, b)) return false;

    auto cells = findMatches(next.board);
    if (cells.empty()) return false;

    // 一次交换只扣一步，连消轮次从 1 开始。
    --next.movesLeft;
    int movePoints = 0;
    while (!cells.empty()) {
        CascadeRound& round = lastRounds_.emplace_back();
        round.before = next.board;
        // 在消除时记录实际移动和补充的宝石，供界面逐轮播放。
        const int count = eliminate(next.board, cells, next.rng, &round.falls);
        round.after = next.board;
        round.points = pointsFor(count, static_cast<int>(lastRounds_.size()));
        next.stats.totalRemoved += count;
        movePoints = accumulatePoints(movePoints, round.points);
        next.score = accumulatePoints(next.score, round.points);

        // eliminate 按值接收队列，原队列仍保留本轮所有去重后的坐标。
        round.removed.reserve(cells.size());
        while (!cells.empty()) {
            round.removed.push_back(cells.front());
            cells.pop();
        }
        cells = findMatches(next.board);
    }

    const int chain = static_cast<int>(lastRounds_.size());
    next.stats.maxChain = std::max(next.stats.maxChain, chain);
    next.stats.bestMove = std::max(next.stats.bestMove, movePoints);

    if (next.movesLeft > 0 && !hasValidMove(next.board)) {
        // B 的 reshuffleBoard 接入后，仅在洗牌失败时重新生成。
        generatePlayableBoard(next);
        reshuffled_ = true;
    }

    // 保存交换前的完整状态，让一次撤销能恢复整个回合。
    saveHistory(history_, game_);
    game_ = next;
    return true;
}

bool GameController::undoLastMove() {
    lastRounds_.clear();
    reshuffled_ = false;
    return undo(history_, game_);
}
