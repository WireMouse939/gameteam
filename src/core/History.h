#pragma once
#include "GameTypes.h"

#include <memory>

// 链式栈版本
class History {
public:
    History() = default;
    ~History() noexcept;
    History(const History&) = delete;
    History& operator=(const History&) = delete;

private:
    struct Node {
        explicit Node(const Game& before) : state(before) {}
        Game state;
        std::unique_ptr<Node> next;
    };

    std::unique_ptr<Node> top;
    void pop() noexcept;  // 仅非空
    void clear() noexcept;

    friend void saveHistory(History& h, const Game& before);
    friend bool undo(History& h, Game& game);
    friend void clearHistory(History& h);
};

// 仅在 playMove 成功之后，保存交换前的完整副本。
void saveHistory(History& h, const Game& before);
// 空栈返回 false，game 不变。
bool undo(History& h, Game& game);
void clearHistory(History& h);
