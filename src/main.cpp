#include "core/GameController.h"
#include "storage/Ranking.h"
#include "ui/GameView.h"

#include <vector>

// 步数模式按 30 → 20 → 40 → 30 循环切换。
static int nextMode(int moves) {
    if (moves == 30) return 20;
    if (moves == 20) return 40;
    return 30;
}

// 菜单显示选中档，对局和结算显示本局所属档位。
static void refreshRanking(ViewState& view, const Game& game) {
    const int moves = view.screen == Screen::Menu ? view.selectedMoves : game.initialMoves;
    std::vector<int> scores;
    view.rankingAvailable = loadRanking(moves, scores);
    // 空榜可以产生首条纪录，读取失败时无法判断是否破纪录。
    view.newRecord = view.screen == Screen::Result && view.rankingAvailable
                     && isNewRecord(scores, game.score);
    showRanking(moves, scores);
}

// 只有已结算的对局才写榜，撤销或从菜单退出不会重复保存。
static void finishGame(const Game& game, const ViewState& view) {
    if (view.screen != Screen::Result || game.movesLeft != 0) return;
    if (!saveScore(game.initialMoves, game.score)) {
        showNotice(L"成绩保存失败，本局成绩未写入排行榜。");
    }
}

static void beginGame(GameController& controller, ViewState& view) {
    if (!GameController::isValidMode(view.selectedMoves)) return;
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
    const auto& rounds = controller.getLastRounds();
    for (const auto& round : rounds) {
        animateCascade(round, number++);
    }
    // 最后一轮结束后，才从无解棋盘切换到控制器保存的新棋盘。
    if (controller.wasReshuffled() && !rounds.empty()) {
        animateReshuffle(rounds.back().after, controller.getGame().board);
    }
}

static void handleMenuAction(GameController& controller, ViewState& view, const Action& action) {
    if (action.type == ActionType::Start) {
        beginGame(controller, view);
        return;
    }

    // 选档只刷新榜单，点击开始后才生成棋盘。
    if (action.type == ActionType::ChangeMode) {
        view.selectedMoves = nextMode(view.selectedMoves);
    } else if (action.type == ActionType::SelectMode && GameController::isValidMode(action.moves)) {
        view.selectedMoves = action.moves;
    } else {
        return;
    }
    refreshRanking(view, controller.getGame());
}

static void handlePlayingAction(GameController& controller, ViewState& view, const Action& action) {
    switch (action.type) {
    case ActionType::Swap:
        handleSwap(controller, action.a, action.b);
        if (controller.getGame().movesLeft == 0) {
            view.screen = Screen::Result;
            refreshRanking(view, controller.getGame());
        }
        break;
    case ActionType::Hint: {
        Pos a{}, b{};
        int firstCount = 0;
        if (controller.getHint(a, b, &firstCount)) showHint(a, b, firstCount);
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
    case ActionType::ChangeMode: {
        const Game& game = controller.getGame();
        if (game.movesLeft == game.initialMoves) {
            view.selectedMoves = nextMode(view.selectedMoves);
            beginGame(controller, view);
        }
        break;
    }
    default:
        break;
    }
}

static void handlePausedAction(GameController& controller, ViewState& view, const Action& action) {
    if (action.type == ActionType::Resume) {
        view.screen = Screen::Playing;
    } else if (action.type == ActionType::Restart) {
        beginGame(controller, view);
    } else if (action.type == ActionType::BackToMenu) {
        view.screen = Screen::Menu;
        refreshRanking(view, controller.getGame());
    }
}

static void handleResultAction(GameController& controller, ViewState& view, const Action& action) {
    if (action.type == ActionType::Undo) {
        if (controller.undoLastMove()) {
            view.screen = Screen::Playing;
            view.newRecord = false;
        }
        return;
    }

    // 先确认要离开结算页，再按旧档位保存一次成绩。
    if (action.type != ActionType::BackToMenu && action.type != ActionType::Restart &&
        action.type != ActionType::ChangeMode) return;

    finishGame(controller.getGame(), view);
    if (action.type == ActionType::BackToMenu) {
        view.screen = Screen::Menu;
        refreshRanking(view, controller.getGame());
    } else {
        if (action.type == ActionType::ChangeMode) {
            view.selectedMoves = nextMode(view.selectedMoves);
        }
        beginGame(controller, view);
    }
}

int main() {
    if (!openView()) return 1;

    GameController controller;
    ViewState view;
    // 菜单先显示默认档榜单，玩家点击开始后再生成棋盘。
    refreshRanking(view, controller.getGame());

    while (true) {
        draw(controller.getGame(), view);
        const Action action = readAction();
        if (action.type == ActionType::Quit) break;

        switch (view.screen) {
        case Screen::Menu:
            handleMenuAction(controller, view, action);
            break;
        case Screen::Playing:
            handlePlayingAction(controller, view, action);
            break;
        case Screen::Paused:
            handlePausedAction(controller, view, action);
            break;
        case Screen::Result:
            handleResultAction(controller, view, action);
            break;
        }
    }

    finishGame(controller.getGame(), view);
    closeView();
    return 0;
}
