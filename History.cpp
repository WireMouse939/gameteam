#include "History.h"

#include <utility>

void saveHistory(History& h, const Game& before) {
    // 分配和复制完成后才接入原链。
    auto node = std::make_unique<History::Node>(before);
    node->next = std::move(h.top);
    h.top = std::move(node);
}

void History::pop() noexcept {
    auto old = std::move(top);
    top = std::move(old->next);  // old 离开作用域时只释放当前节点
}

bool undo(History& h, Game& game) {
    if (!h.top) {
        return false;
    }
    game = h.top->state;
    h.pop();
    return true;
}

void History::clear() noexcept {
    while (top) {
        pop();
    }
}

void clearHistory(History& h) {
    h.clear();
}

History::~History() noexcept {
    clear();
}
