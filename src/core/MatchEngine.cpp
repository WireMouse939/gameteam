#include "MatchEngine.h"
#include "Board.h"

#include <algorithm>
#include <array>

std::queue<Pos> findMatches(const Board& board) {
    bool marked[N][N]{};

    // 沿一行或一列扫描。每个同色段占据 [begin, end)，0 不参与匹配。
    auto scanLine = [&](int row, int col, int dr, int dc) {
        int begin = 0;
        while (begin < N) {
            const int color = board[row + begin * dr][col + begin * dc];
            int end = begin + 1;
            while (end < N && board[row + end * dr][col + end * dc] == color) {
                ++end;
            }
            if (color != 0 && end - begin >= 3) {
                for (int i = begin; i < end; ++i) {
                    marked[row + i * dr][col + i * dc] = true;
                }
            }
            begin = end;
        }
    };

    for (int i = 0; i < N; ++i) {
        scanLine(i, 0, 0, 1); // 第 i 行
        scanLine(0, i, 1, 0); // 第 i 列
    }

    // 横纵共用一张标记表，交叉点自然去重。
    std::queue<Pos> cells;
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            if (marked[r][c]) {
                cells.push({r, c});
            }
        }
    }
    return cells;
}

namespace {
enum class SearchMode { FirstValid, Best };

struct Move {
    Pos from{}, to{};
    int count = 0;
};

Move searchMoves(const Board& board, SearchMode mode) {
    // 每对相邻格只试一次。方向顺序也决定了提示并列时的优先级。
    constexpr Pos directions[] = {{0, 1}, {1, 0}};
    Move best;
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            const Pos from{r, c};
            for (Pos dir : directions) {
                const Pos to{r + dir.row, c + dir.col};
                if (to.row >= N || to.col >= N) continue;
                if (board[r][c] == board[to.row][to.col]) continue;

                Board trial = board;
                if (!swapAdjacent(trial, from, to)) continue;
                const int count = static_cast<int>(findMatches(trial).size());
                if (count > best.count) {
                    best = {from, to, count};
                    if (mode == SearchMode::FirstValid) return best;
                }
            }
        }
    }
    return best;
}
}  // namespace

bool findHint(const Board& board, Pos& a, Pos& b, int* firstCount) {
    const Move best = searchMoves(board, SearchMode::Best);
    if (firstCount) *firstCount = best.count;
    if (best.count == 0) return false;

    a = best.from;
    b = best.to;
    return true;
}

bool hasValidMove(const Board& board) {
    return searchMoves(board, SearchMode::FirstValid).count > 0;
}

bool reshuffleBoard(Board& board, std::mt19937& rng) {
    constexpr int maxAttempts = 100;
    std::array<int, N * N> gems{};
    for (int i = 0; i < N * N; ++i) {
        gems[i] = board[i / N][i % N];
        if (gems[i] < 1 || gems[i] > ColorCount) return false;
    }

    // 只打乱已有的宝石，候选棋盘通过两项检查后才替换原棋盘。
    Board candidate{};
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        std::shuffle(gems.begin(), gems.end(), rng);
        for (int i = 0; i < N * N; ++i) {
            candidate[i / N][i % N] = gems[i];
        }
        if (findMatches(candidate).empty() && hasValidMove(candidate)) {
            board = candidate;
            return true;
        }
    }
    return false;
}
