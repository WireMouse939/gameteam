#include "Ranking.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <functional>
namespace {
using Rankings = std::map<int, std::vector<int>>;
bool valid(int mode) { return mode == 20 || mode == 30 || mode == 40; }
void trim(std::vector<int>& scores) {
    std::sort(scores.begin(), scores.end(), std::greater<int>());
    if (scores.size() > 5) scores.resize(5);
}
bool read(Rankings& data) {
    std::ifstream in("rankings.txt");
    if (!in) {
        std::error_code ec;
        return !std::filesystem::exists("rankings.txt", ec) && !ec;
    }
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        int mode, score; std::string extra;
        if (row >> mode >> score && !(row >> extra) && valid(mode) && score >= 0) {
            data[mode].push_back(score); trim(data[mode]);
        }
    }
    return !in.bad();
}
}
std::vector<int> loadRanking(int initialMoves) {
    Rankings data;
    if (!valid(initialMoves) || !read(data)) return {};
    return data[initialMoves];
}
bool saveScore(int initialMoves, int score) {
    if (!valid(initialMoves) || score < 0) return false;
    Rankings data;
    if (!read(data)) return false;
    auto& scores = data[initialMoves];
    scores.push_back(score); trim(scores);
    std::ofstream out("rankings.txt", std::ios::trunc);
    if (!out) return false;
    for (const auto& entry : data)
        for (int value : entry.second) out << entry.first << ' ' << value << '\n';
    out.close();
    return !out.fail();
}
