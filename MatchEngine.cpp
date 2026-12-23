#include "MatchEngine.h"
#include "Board.h"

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

bool findHint(const Board& board, Pos& a, Pos& b) {
    std::size_t bestCount = 0;
    auto tryMove = [&](Pos from, Pos to) {
        Board trial = board;
        if (!swapAdjacent(trial, from, to)) return;

        // findMatches 已对交叉点去重。只比较首轮，平分时保留先找到的走法。
        const auto count = findMatches(trial).size();
        if (count > bestCount) {
            bestCount = count;
            a = from;
            b = to;
        }
    };

    // 每对相邻格只尝试一次。
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            if (c + 1 < N) tryMove({r, c}, {r, c + 1});
            if (r + 1 < N) tryMove({r, c}, {r + 1, c});
        }
    }
    return bestCount > 0;
}

bool hasValidMove(const Board& board) {
    Pos a{}, b{};
    return findHint(board, a, b);
}
