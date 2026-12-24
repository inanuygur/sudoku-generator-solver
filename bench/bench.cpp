// Usage: sudoku_bench [puzzles per difficulty, default 200]
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

#include "sudoku/generator.hpp"
#include "sudoku/solver.hpp"

namespace {

using Clock = std::chrono::steady_clock;

double microseconds_since(Clock::time_point start) {
    return std::chrono::duration<double, std::micro>(Clock::now() - start).count();
}

struct Summary {
    double mean = 0;
    double max = 0;
};

Summary summarize(const std::vector<double>& values) {
    Summary s;
    for (const double v : values) {
        s.mean += v / static_cast<double>(values.size());
        s.max = std::max(s.max, v);
    }
    return s;
}

void bench(const char* name, sudoku::Difficulty difficulty, int count) {
    std::vector<double> generate_us;
    std::vector<double> solve_us;
    std::vector<double> nodes;
    std::vector<double> clues;
    for (int seed = 1; seed <= count; ++seed) {
        std::mt19937_64 rng(static_cast<std::uint64_t>(seed));
        auto start = Clock::now();
        const auto puzzle = sudoku::generate(difficulty, rng);
        generate_us.push_back(microseconds_since(start));

        sudoku::SolveStats stats;
        start = Clock::now();
        const auto solution = sudoku::solve(puzzle.clues, &stats);
        solve_us.push_back(microseconds_since(start));
        if (!solution || *solution != puzzle.solution) {
            std::cerr << "wrong solution for seed " << seed << '\n';
            std::exit(EXIT_FAILURE);
        }
        nodes.push_back(static_cast<double>(stats.nodes));
        clues.push_back(puzzle.clues.clue_count());
    }
    const Summary g = summarize(generate_us);
    const Summary s = summarize(solve_us);
    const Summary n = summarize(nodes);
    std::cout << std::left << std::setw(8) << name << std::right << std::fixed
              << std::setprecision(1) << std::setw(8) << summarize(clues).mean << std::setw(12)
              << g.mean << std::setw(12) << g.max << std::setw(12) << s.mean << std::setw(12)
              << s.max << std::setw(12) << n.mean << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    const int count = argc > 1 ? std::atoi(argv[1]) : 200;
    if (count <= 0) {
        std::cerr << "puzzle count must be a positive integer\n";
        return EXIT_FAILURE;
    }
    std::cout << count << " puzzles per difficulty, seeds 1.." << count << ", times in us\n"
              << "level      clues    gen mean     gen max  solve mean   solve max  nodes mean\n";
    bench("easy", sudoku::Difficulty::easy, count);
    bench("medium", sudoku::Difficulty::medium, count);
    bench("hard", sudoku::Difficulty::hard, count);
    return EXIT_SUCCESS;
}
