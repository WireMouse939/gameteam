#include "Eliminate.h"

int eliminate(Board& board, std::queue<Pos> cells, std::mt19937& rng) {
    int count = 0;
    while (!cells.empty()) {
        const Pos p = cells.front();
        cells.pop();
        if (p.row < 0 || p.row >= N || p.col < 0 || p.col >= N) {
            continue;
        }
        int& gem = board[p.row][p.col];
        if (gem != 0) {
            gem = 0;
            ++count;
        }
    }
    if (count == 0) {
        return 0;
    }

    std::uniform_int_distribution<int> color(1, ColorCount);
    for (int col = 0; col < N; ++col) {
        // write 指向下一个落点。自底向上搬运，不会覆盖尚未读取的宝石。
        int write = N - 1;
        for (int row = N - 1; row >= 0; --row) {
            if (board[row][col] != 0) {
                board[write][col] = board[row][col];
                --write;
            }
        }
        // 从左到右逐列补充，列内从最低空位向上。允许产生下一轮匹配。
        while (write >= 0) {
            board[write][col] = color(rng);
            --write;
        }
    }
    return count;
}
