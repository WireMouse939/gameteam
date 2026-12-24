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
enum class SearchMode { FirstValid, Best, CheckShuffle };

struct Move {
    Pos from{}, to{};
    int count = 0;
};

// 长度为 3 的窗口沿第 i 行向右滑、沿第 i 列向下滑，找到一组三连就返回。
bool hasAnyMatch(const Board& board) {
    for (int i = 0; i < N; ++i) {
        for (int left = 0, right = 2; right < N; ++left, ++right) {
            const int rowColor = board[i][left];
            if (rowColor != 0 && board[i][left + 1] == rowColor && board[i][right] == rowColor) return true;
            const int colColor = board[left][i];
            if (colColor != 0 && board[left + 1][i] == colColor && board[right][i] == colColor) return true;
        }
    }
    return false;
}

// 模拟 source 的宝石落到 center。仅用于原本没有三连、两格颜色不同的棋盘。
int countAt(const Board& board, Pos center, Pos source) {
    const int color = board[source.row][source.col];
    if (color == 0) return 0;

    auto countDirection = [&](int dr, int dc) {
        int count = 0;
        // 单侧若已有三个连续同色格，交换前就存在三连，因此最多看两格。
        for (int step = 1; step <= 2; ++step) {
            const int r = center.row + step * dr;
            const int c = center.col + step * dc;
            if (r < 0 || r >= N || c < 0 || c >= N) break;
            // source 交换后已变成另一种颜色，不能再读它原来的颜色。
            if (r == source.row && c == source.col) break;
            if (board[r][c] != color) break;
            ++count;
        }
        return count;
    };

    const int horizontal = countDirection(0, -1) + 1 + countDirection(0, 1);
    const int vertical = countDirection(-1, 0) + 1 + countDirection(1, 0);
    if (horizontal >= 3 && vertical >= 3) return horizontal + vertical - 1;
    if (horizontal >= 3) return horizontal;
    if (vertical >= 3) return vertical;
    return 0;
}

// 兼容传入已有三连的棋盘。此时远处的匹配也要计入，不能只看交换位置。
int countByFullScan(const Board& board, Pos from, Pos to) {
    Board trial = board;
    if (!swapAdjacent(trial, from, to)) return 0;
    return static_cast<int>(findMatches(trial).size());
}

Move searchMoves(const Board& board, SearchMode mode) {
    const bool stable = !hasAnyMatch(board);
    if (mode == SearchMode::CheckShuffle && !stable) return {};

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

                int count;
                if (stable) {
                    // 新匹配必经交换点。两点换入的颜色不同，匹配集合不会重叠。
                    count = countAt(board, from, to);
                    if (mode != SearchMode::Best && count > 0) return {from, to, count};
                    count += countAt(board, to, from);
                } else {
                    count = countByFullScan(board, from, to);
                }
                if (count > best.count) {
                    best = {from, to, count};
                    if (mode != SearchMode::Best) return best;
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
        if (searchMoves(candidate, SearchMode::CheckShuffle).count > 0) {
            board = candidate;
            return true;
        }
    }
    return false;
}
