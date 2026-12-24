#pragma once
#include <vector>
std::vector<int> loadRanking(int initialMoves);
bool saveScore(int initialMoves, int score);
bool loadRanking(int initialMoves, std::vector<int>& scores);
bool isNewRecord(const std::vector<int>& scores, int score);
