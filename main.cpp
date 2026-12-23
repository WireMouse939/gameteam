#include "GameController.h"
#include "GameView.h"

// 步数模式按 30 → 20 → 40 → 30 循环切换。
static int nextMode(int moves) {
    if (moves == 30) return 20;
    if (moves == 20) return 40;
    return 30;
}

int main() {
    GameController controller;
    if (!openView()) {
        return 1;
    }

    controller.startGame();

    // 每轮先显示最新状态，再等待玩家操作。
    // 步数用完后仍保留窗口，方便玩家撤销、重开或退出。
    while (true) {
        const Game& game = controller.getGame();
        draw(game);
        const Action action = readAction();

        switch (action.type) {
        case ActionType::Swap:
            controller.playMove(action.a, action.b);
            break;
        case ActionType::Undo:
            controller.undoLastMove();
            break;
        case ActionType::Restart:
            controller.startGame(game.initialMoves);
            break;
        case ActionType::ChangeMode:
            // 仅在开局或结算时切换，避免误清正在进行的游戏。
            if (game.movesLeft == game.initialMoves || game.movesLeft == 0) {
                controller.startGame(nextMode(game.initialMoves));
            }
            break;
        case ActionType::Hint:
            // 等 findHint 和 showHint 接口就绪后接入提示。
            break;
        case ActionType::Quit:
            closeView();
            return 0;
        }
    }
}
