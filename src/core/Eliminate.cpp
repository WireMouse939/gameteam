#include "Eliminate.h"

int eliminate(Board& board, std::queue<Pos> cells, std::mt19937& rng,
              std::vector<GemFall>* falls) {
    if (falls) falls->clear();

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
                if (row != write) {
                    const int gem = board[row][col];
                    board[write][col] = gem;
                    if (falls) falls->push_back({{row, col}, {write, col}, gem});
                }
                --write;
            }
        }
        // 从左到右逐列补充，列内从最低空位向上。允许产生下一轮匹配。
        // 每列从 -1 行开始，最低的空位先补。记录和棋盘共用一次抽取结果。
        int spawnRow = -1;
        while (write >= 0) {
            const int gem = color(rng);
            board[write][col] = gem;
            if (falls) falls->push_back({{spawnRow, col}, {write, col}, gem});
            --spawnRow;
            --write;
        }
    }
    return count;
}
