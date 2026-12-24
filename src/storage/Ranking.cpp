#include "Ranking.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <functional>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
namespace {
using Rankings = std::map<int, std::vector<int>>;
bool valid(int mode) {
    return mode == 20 || mode == 30 || mode == 40;
}
void trim(std::vector<int>& scores) {
    std::sort(scores.begin(), scores.end(), std::greater<int>());
    if (scores.size() > 5) scores.resize(5);
}
bool read(Rankings& data) {
    std::error_code ec;
    const auto status = std::filesystem::symlink_status("rankings.txt", ec);
    if (status.type() == std::filesystem::file_type::not_found) return true;
    if (ec || !std::filesystem::is_regular_file(status)) return false;
    std::ifstream in("rankings.txt");
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        int mode, score; std::string extra;
        if (row >> mode >> score && !(row >> extra) && valid(mode) && score >= 0) {
            data[mode].push_back(score); trim(data[mode]);
        }
    }
    return in.eof() && !in.bad();
}
}
std::vector<int> loadRanking(int initialMoves) {
    std::vector<int> scores;
    loadRanking(initialMoves, scores);
    return scores;
}
bool loadRanking(int initialMoves, std::vector<int>& scores) {
    scores.clear();
    Rankings data;
    if (!valid(initialMoves) || !read(data)) return false;
    scores = data[initialMoves];
    return true;
}
bool isNewRecord(const std::vector<int>& scores, int score) {
    return score > 0 && (scores.empty() || score > scores.front());
}
bool saveScore(int initialMoves, int score) {
    if (!valid(initialMoves) || score < 0) return false;
    Rankings data;
    if (!read(data)) return false;
    auto& scores = data[initialMoves];
    scores.push_back(score); trim(scores);
    // 独占创建同目录暂存目录。
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path staging = "rankings.txt.tmp";
    if (!fs::create_directory(staging, ec)) return false;
    const fs::path temp = "rankings.txt.tmpfile";
    if (fs::symlink_status(temp, ec).type() != fs::file_type::not_found) {
        fs::remove(staging, ec); 
        return false;
    }
    auto cleanup = [&] {
        std::error_code ignored;
        fs::remove(temp, ignored);
        fs::remove(staging, ignored);
    };
    std::ofstream out(temp, std::ios::trunc);
    if (!out) { cleanup(); return false; }
    for (const auto& entry : data)
        for (int value : entry.second) out << entry.first << ' ' << value << '\n';
    out.close();
    if (out.fail()) { cleanup(); return false; }
#ifdef _WIN32
    const bool replaced = MoveFileExW(temp.c_str(), L"rankings.txt", MOVEFILE_REPLACE_EXISTING) != 0;
#else
    fs::rename(temp, "rankings.txt", ec);
    const bool replaced = !ec;
#endif
    cleanup();
    return replaced;
}
