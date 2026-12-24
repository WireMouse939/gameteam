#pragma once
#include "GameTypes.h"
#include <queue>
#include <random>

std::queue<Pos> findMatches(const Board& board);

bool findHint(const Board& board, Pos& a, Pos& b, int* firstCount = nullptr);

bool hasValidMove(const Board& board);

bool reshuffleBoard(Board& board, std::mt19937& rng);
