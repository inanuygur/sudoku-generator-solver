#pragma once

#include <random>

#include "sudoku/board.hpp"

namespace sudoku {

enum class Difficulty { easy, medium, hard };

struct Puzzle {
    Board clues;
    Board solution;
};

// Clue count aimed for: easy 40, medium 32, hard 24.
// Difficulty is defined by clue count only, not by the solving techniques required.
int target_clues(Difficulty difficulty);

// Builds a random full grid, then removes cells in random order, keeping a removal
// only if the puzzle still has exactly one solution.
//
// The result has at least target clues (clamped to 0..81). It can have MORE than
// the target: generation stops once no remaining clue can be removed without
// losing uniqueness, which is common for targets in the low 20s.
//
// The same generator state yields the same puzzle on every platform.
Puzzle generate(int target, std::mt19937_64& rng);
Puzzle generate(Difficulty difficulty, std::mt19937_64& rng);

}  // namespace sudoku
