#include "GameController.h"
#include "GameView.h"

int main() {
    GameController controller;
    if (!openView()) {
        return 1;
    }

    controller.startGame();

    // 每轮先显示最新状态，再等待玩家操作。
    // 步数用完后仍保留窗口，方便玩家撤销、重开或退出。
    while (true) {
        draw(controller.getGame());
        const Action action = readAction();

        switch (action.type) {
        case ActionType::Swap:
            controller.playMove(action.a, action.b);
            break;
        case ActionType::Undo:
            controller.undoLastMove();
            break;
        case ActionType::Restart:
            controller.startGame();
            break;
        case ActionType::Quit:
            closeView();
            return 0;
        }
    }
}
