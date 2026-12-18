#include "Board.h"

#include <cstdlib>
#include <utility>

void fillBoard(Board& board, std::mt19937& rng) {
    // 每格最多有两种颜色会形成三连，至少三种颜色才能保证有得选。
    static_assert(ColorCount >= 3);
    std::uniform_int_distribution<int> randomColor(1, ColorCount);

    for (int row = 0; row < N; ++row) {
        for (int col = 0; col < N; ++col) {
            // 按行填充，只需要检查已经填好的左边两格和上面两格。
            int color;
            bool horizontal, vertical;
            do {
                color = randomColor(rng);
                horizontal = col >= 2 && board[row][col - 1] == color
                                      && board[row][col - 2] == color;
                vertical = row >= 2 && board[row - 1][col] == color
                                    && board[row - 2][col] == color;
            } while (horizontal || vertical);

            board[row][col] = color;
        }
    }
}

static bool insideBoard(Pos p) {
    return p.row >= 0 && p.row < N && p.col >= 0 && p.col < N;
}

bool swapAdjacent(Board& board, Pos a, Pos b) {
    if (!insideBoard(a) || !insideBoard(b)) return false;

    // 上下或左右相邻的两格，行差和列差的绝对值之和恰好为 1。
    int distance = std::abs(a.row - b.row) + std::abs(a.col - b.col);
    if (distance != 1) return false;

    std::swap(board[a.row][a.col], board[b.row][b.col]);
    return true;
}
