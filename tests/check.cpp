#include "../src/core/GameController.h"
#include "../src/core/Board.h"
#include "../src/core/MatchEngine.h"
#include "../src/core/Eliminate.h"
#include "../src/core/Score.h"
#include "../src/storage/Ranking.h"
#include <cassert>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <chrono>

namespace fs = std::filesystem;

bool same(const Game& a, const Game& b) {
    return a.board == b.board
        && a.score == b.score
        && a.movesLeft == b.movesLeft
        && a.initialMoves == b.initialMoves
        && a.rng == b.rng;
}

Board dead() {
    Board b{};
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) 
            b[r][c] = 1 + (r + c) % 5;
    }
    return b;
}

void full(const Board& b) {
    for (auto row : b) {
        for (int x : row) 
            assert(x >= 1 && x <= ColorCount);
    }
}

void verifyRound(const CascadeRound& round) {
    Board rebuilt = round.before;
    std::set<std::pair<int, int>> removed, targets;
    for (auto p : round.removed) {
        assert(removed.emplace(p.row, p.col).second);
        rebuilt[p.row][p.col] = 0;
    }
    for (auto f : round.falls) {
        assert(f.to.row >= 0 && f.to.row < N && f.to.col >= 0 && f.to.col < N);
        assert(targets.emplace(f.to.row, f.to.col).second);
        if (f.from.row >= 0) {
            assert(round.before[f.from.row][f.from.col] == f.color);
            rebuilt[f.from.row][f.from.col] = 0;
        }
    }
    for (auto f : round.falls) {
        rebuilt[f.to.row][f.to.col] = f.color;
    }
    assert(rebuilt == round.after);
}

int main() {

    // 1. Score calculation
    assert(pointsFor(1, 500000000) == std::numeric_limits<int>::max());
    assert(pointsFor(3, 1) == 30
        && pointsFor(3, 2) == 60
        && pointsFor(0, 2) == 0
        && pointsFor(3, -1) == 0);
    std::cout << "PASS score\n";

    // 2. Board boundaries and cross matches
    Board b = dead();
    Pos a{}, z{};
    assert(!findHint(b, a, z));
    assert(b == dead());
    for (int r : {0, N - 1}) {
        for (int c : {0, N - 1}) {
            Board x = b;
            assert(!swapAdjacent(x, {r, c}, {r == 0 ? -1 : N, c}));
            assert(!swapAdjacent(x, {r, c}, {r, c == 0 ? -1 : N}));
            assert(x == b);
            assert(swapAdjacent(x, {r, c}, {r == 0 ? 1 : N - 2, c}));
            assert(x[r][c] == b[r == 0 ? 1 : N - 2][c]);
        }
    }
    b = dead();
    for (int i = 1; i <= 3; ++i) {
        b[2][i] = 5;
        b[i][2] = 5;
    }
    auto q = findMatches(b);
    assert(q.size() == 5);
    std::mt19937 rng(42);
    assert(eliminate(b, q, rng) == 5);
    assert(pointsFor(5, 1) == 50);
    full(b);
    std::cout << "PASS cross, boundaries, dead board\n";

    // 3. Controller, hints, undo and restart
    GameController g(42);
    g.startGame(20);
    Game before = g.getGame();
    assert(before.movesLeft == 20 && before.initialMoves == 20);
    assert(findMatches(before.board).empty());
    assert(!g.playMove({-1, 0}, {0, 0}));
    assert(!g.playMove({0, 0}, {1, 1}));
    assert(same(before, g.getGame()));
    assert(!g.undoLastMove());
    bool invalid = false;
    size_t best = 0;
    Pos ba{}, bb{};
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            for (Pos p : {Pos{r, c + 1}, Pos{r + 1, c}}) {
                Board x = before.board;
                if (!swapAdjacent(x, {r, c}, p)) {
                    continue;
                }
                auto n = findMatches(x).size();
                if (n > best) {
                    best = n;
                    ba = {r, c};
                    bb = p;
                }
                if (!n) {
                    assert(!g.playMove({r, c}, p));
                    assert(same(before, g.getGame()));
                    invalid = true;
                }
            }
        }
    }
    assert(invalid && !g.undoLastMove());
    assert(g.getHint(a, z));
    assert(a.row == ba.row && a.col == ba.col && z.row == bb.row && z.col == bb.col);
    assert(same(before, g.getGame()));
    assert(!g.undoLastMove());
    assert(g.playMove(a, z));
    Game after = g.getGame();
    assert(after.rng != before.rng);
    assert(after.movesLeft == 19);
    assert(g.undoLastMove());
    assert(g.getLastRounds().empty());
    assert(same(before, g.getGame()));
    assert(g.playMove(a, z));
    assert(same(after, g.getGame()));
    g.startGame(20);
    assert(!g.undoLastMove() && g.getGame().movesLeft == 20);
    std::cout << "PASS controller rejection, hint, undo, restart\n";

    // 4. Cascades and animation records
    bool cascade = false;
    for (int attempt = 0; attempt < 100 && !cascade; ++attempt) {
        g.startGame(30);
        Game old = g.getGame();
        assert(g.getHint(a, z));
        assert(g.playMove(a, z));
        const auto& rounds = g.getLastRounds();
        int total = 0;
        for (size_t i = 0; i < rounds.size(); ++i) {
            verifyRound(rounds[i]);
            assert(rounds[i].points == pointsFor((int) rounds[i].removed.size(), (int) i + 1));
            total += rounds[i].points;
            if (i) {
                assert(rounds[i - 1].after == rounds[i].before);
            }
        }
        assert(g.getGame().score == total && g.getGame().movesLeft == 29);
        full(g.getGame().board);
        assert(findMatches(g.getGame().board).empty());
        if (rounds.size() == 2) {
            cascade = true;
            std::cout
                << "PASS two rounds: attempt=" << attempt
                << " swap=" << a.row << "," << a.col
                << " -> " << z.row << "," << z.col
                << " counts=" << rounds[0].removed.size() << ","
                << rounds[1].removed.size()
                << " score=" << total
                << " board=";
            for (auto row : old.board) {
                for (int x : row) std::cout << x; 
                std::cout << "/";
            }
            std::cout << "\n";
        }
        assert(g.undoLastMove());
        assert(g.getLastRounds().empty());
    }
    assert(cascade);

    // 5. Ranking persistence
    auto cwd = fs::current_path();
    auto temp = fs::temp_directory_path() /
        ("gem-ranking-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(temp));
    fs::current_path(temp);
    assert(loadRanking(20).empty());
    for (int x : {10, 50, 30, 50, 20, 40}) {
        assert(saveScore(20, x));
    }
    assert((loadRanking(20) == std::vector<int>{50, 50, 40, 30, 20}));
    assert(saveScore(30, 99) && saveScore(40, 88));
    {
        std::ofstream out("rankings.txt", std::ios::app);
        out << "bad\n20 -5\n25 999\n20 999 junk\n";
    }
    assert((loadRanking(20) == std::vector<int>{50, 50, 40, 30, 20}));
    assert((loadRanking(30) == std::vector<int>{99}));
    assert((loadRanking(40) == std::vector<int>{88}));
    assert(!saveScore(25, 1) && !saveScore(20, -1));
    fs::remove("rankings.txt");
    fs::create_directory("rankings.txt");
    assert(!saveScore(20, 1));
    fs::current_path(cwd);
    fs::remove_all(temp);
    std::cout << "PASS rankings\n";
}
