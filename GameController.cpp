#include "GameController.h"
#include "Board.h"
#include "MatchEngine.h"
#include "Eliminate.h"
#include "Score.h"

// 开局和局中无解时都需要新棋盘。这里只换棋盘，保留分数和步数。
static void generatePlayableBoard(Game& game) {
    do {
        fillBoard(game.board, game.rng);
    } while (!hasValidMove(game.board));
}

void GameController::startGame(int moves) {
    clearHistory(history_);
    lastRounds_.clear();
    game_.score = 0;
    game_.initialMoves = moves;
    game_.movesLeft = moves;
    generatePlayableBoard(game_);
}

bool GameController::playMove(Pos a, Pos b) {
    if (game_.movesLeft <= 0) return false;

    // 先在副本上处理整回合，无效交换不会改变当前游戏或历史记录。
    Game next = game_;
    if (!swapAdjacent(next.board, a, b)) return false;

    auto cells = findMatches(next.board);
    if (cells.empty()) return false;

    // 一次交换只扣一步，连消轮次从 1 开始。
    --next.movesLeft;
    int round = 1;
    while (!cells.empty()) {
        int count = eliminate(next.board, cells, next.rng);
        next.score += pointsFor(count, round);
        ++round;
        cells = findMatches(next.board);
    }

    if (next.movesLeft > 0 && !hasValidMove(next.board)) {
        generatePlayableBoard(next);
    }

    // 保存交换前的完整状态，让一次撤销能恢复整个回合。
    saveHistory(history_, game_);
    game_ = next;
    return true;
}

bool GameController::undoLastMove() {
    return undo(history_, game_);
}
