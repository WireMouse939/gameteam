#include "GameController.h"
#include "GameView.h"

// C 的新版界面到位后，编译时加 -DGEM_VIEW_V2 启用提示和动画。
// D 的 Ranking.h 和 Ranking.cpp 到位后加 -DGEM_RANKING 启用成绩保存。
#ifdef GEM_RANKING
#include "Ranking.h"
#include <iostream>
#endif

// 步数模式按 30 → 20 → 40 → 30 循环切换。
static int nextMode(int moves) {
    if (moves == 30) return 20;
    if (moves == 20) return 40;
    return 30;
}

// 只在离开已结束的对局时保存，允许玩家在结算画面撤销最后一步。
static void finishGame(const Game& game) {
    if (game.movesLeft != 0) return;
#ifdef GEM_RANKING
    if (!saveScore(game.initialMoves, game.score)) {
        std::cerr << "Failed to save score.\n";
    }
#endif
}

static void beginGame(GameController& controller, int moves) {
    controller.startGame(moves);
#if defined(GEM_VIEW_V2) && defined(GEM_RANKING)
    showRanking(moves, loadRanking(moves));
#endif
}

static void handleSwap(GameController& controller, Pos a, Pos b) {
#ifdef GEM_VIEW_V2
    // 只为相邻格播放交换或回弹。棋盘快照必须在 playMove 前保存。
    const Game& game = controller.getGame();
    if (game.movesLeft <= 0) return;
    const auto inside = [](Pos p) {
        return p.row >= 0 && p.row < N && p.col >= 0 && p.col < N;
    };
    if (!inside(a) || !inside(b)) return;
    const int dr = a.row - b.row;
    const int dc = a.col - b.col;
    if (dr * dr + dc * dc != 1) return;
    const Board before = game.board;
    const bool accepted = controller.playMove(a, b);
    animateSwap(before, a, b, accepted);
    if (!accepted) return;

    int number = 1;
    for (const auto& round : controller.getLastRounds()) {
        animateCascade(round, number++);
    }
#else
    controller.playMove(a, b);
#endif
}

int main() {
    GameController controller;
    if (!openView()) {
        return 1;
    }

    beginGame(controller, InitialMoves);

    // 每轮先显示最新状态，再等待玩家操作。
    // 步数用完后仍保留窗口，方便玩家撤销、重开或退出。
    while (true) {
        const Game& game = controller.getGame();
        draw(game);
        const Action action = readAction();

        switch (action.type) {
        case ActionType::Swap:
            handleSwap(controller, action.a, action.b);
            break;
        case ActionType::Undo:
            controller.undoLastMove();
            break;
        case ActionType::Restart:
            finishGame(game);
            beginGame(controller, game.initialMoves);
            break;
        case ActionType::ChangeMode:
            // 仅在开局或结算时切换，避免误清正在进行的游戏。
            if (game.movesLeft == game.initialMoves || game.movesLeft == 0) {
                finishGame(game);
                beginGame(controller, nextMode(game.initialMoves));
            }
            break;
        case ActionType::Hint:
#ifdef GEM_VIEW_V2
            {
                Pos a{}, b{};
                if (controller.getHint(a, b)) showHint(a, b);
            }
#endif
            break;
        case ActionType::Quit:
            finishGame(game);
            closeView();
            return 0;
        }
    }
}
