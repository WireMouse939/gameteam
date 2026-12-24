#include "core/GameController.h"
#include "ui/GameView.h"

#include "storage/Ranking.h"
#include <iostream>

// 步数模式按 30 → 20 → 40 → 30 循环切换。
static int nextMode(int moves) {
    if (moves == 30) return 20;
    if (moves == 20) return 40;
    return 30;
}

// 菜单按选中档读取，不能使用上一局残留的 Game::initialMoves。
static void refreshRanking(ViewState& view, const Game& game) {
    // D 增加带返回状态的读取接口后，区分读取失败与空榜。
    const auto scores = loadRanking(view.selectedMoves);
    view.newRecord = view.screen == Screen::Result && game.score > 0
                     && (scores.empty() || game.score > scores.front());
    showRanking(view.selectedMoves, scores);
}

// 只在离开结算页时调用。撤销、重绘和从菜单退出不写榜。
static void finishGame(const Game& game, const ViewState& view) {
    if (view.screen != Screen::Result || game.movesLeft != 0) return;
    if (!saveScore(game.initialMoves, game.score)) {
        std::cerr << "Failed to save score.\n";
    }
}

static void beginGame(GameController& controller, ViewState& view) {
    controller.startGame(view.selectedMoves);
    view.screen = Screen::Playing;
    refreshRanking(view, controller.getGame());
}

static void handleSwap(GameController& controller, Pos a, Pos b) {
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
}

int main() {
    GameController controller;
    if (!openView()) {
        return 1;
    }

    ViewState view;
    // 旧界面没有开始按钮。C 的菜单合入后，这里改为只调用 refreshRanking。
    beginGame(controller, view);

    // 每轮先显示最新状态，再等待玩家操作。
    // 步数用完后仍保留窗口，方便玩家撤销、重开或退出。
    while (true) {
        const Game& game = controller.getGame();
        draw(game);
        const Action action = readAction();

        if (action.type == ActionType::Quit) {
            finishGame(game, view);
            closeView();
            return 0;
        }

        switch (view.screen) {
        case Screen::Menu:
            if (action.type == ActionType::Start) {
                beginGame(controller, view);
            } else if (action.type == ActionType::ChangeMode) {
                view.selectedMoves = nextMode(view.selectedMoves);
                refreshRanking(view, game);
            } else if (action.type == ActionType::SelectMode &&
                       (action.moves == 20 || action.moves == 30 || action.moves == 40)) {
                view.selectedMoves = action.moves;
                refreshRanking(view, game);
            }
            break;

        case Screen::Playing:
            switch (action.type) {
            case ActionType::Swap:
                handleSwap(controller, action.a, action.b);
                if (game.movesLeft == 0) {
                    view.screen = Screen::Result;
                    refreshRanking(view, game);
                }
                break;
            case ActionType::Hint: {
                Pos a{}, b{};
                if (controller.getHint(a, b)) showHint(a, b);
                break;
            }
            case ActionType::Undo:
                controller.undoLastMove();
                break;
            case ActionType::Pause:
                view.screen = Screen::Paused;
                break;
            case ActionType::Restart:
                beginGame(controller, view);
                break;
            case ActionType::ChangeMode:
                if (game.movesLeft == game.initialMoves) {
                    view.selectedMoves = nextMode(view.selectedMoves);
                    beginGame(controller, view);
                }
                break;
            default:
                break;
            }
            break;

        case Screen::Paused:
            if (action.type == ActionType::Resume) {
                view.screen = Screen::Playing;
            } else if (action.type == ActionType::Restart) {
                beginGame(controller, view);
            } else if (action.type == ActionType::BackToMenu) {
                view.screen = Screen::Menu;
                refreshRanking(view, game);
            }
            break;

        case Screen::Result:
            if (action.type == ActionType::Undo) {
                if (controller.undoLastMove()) {
                    view.screen = Screen::Playing;
                    view.newRecord = false;
                }
            } else if (action.type == ActionType::BackToMenu) {
                finishGame(game, view);
                view.screen = Screen::Menu;
                refreshRanking(view, game);
            } else if (action.type == ActionType::Restart ||
                       action.type == ActionType::ChangeMode) {
                finishGame(game, view);
                if (action.type == ActionType::ChangeMode) {
                    view.selectedMoves = nextMode(view.selectedMoves);
                }
                beginGame(controller, view);
            }
            break;
        }
    }
}
