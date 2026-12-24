#include <charconv>
#include <cstdint>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "sudoku/generator.hpp"
#include "sudoku/solver.hpp"

namespace {

constexpr int kExitFailure = 1;
constexpr int kExitUsage = 2;

constexpr std::string_view kUsage =
    "Usage:\n"
    "  sudoku generate [--difficulty easy|medium|hard] [--seed N]\n"
    "  sudoku solve <81 characters, '0' or '.' for empty>\n"
    "  sudoku --help\n";

int usage_error(const std::string& message) {
    std::cerr << "error: " << message << '\n' << kUsage;
    return kExitUsage;
}

std::optional<sudoku::Difficulty> parse_difficulty(std::string_view text) {
    if (text == "easy") {
        return sudoku::Difficulty::easy;
    }
    if (text == "medium") {
        return sudoku::Difficulty::medium;
    }
    if (text == "hard") {
        return sudoku::Difficulty::hard;
    }
    return std::nullopt;
}

std::optional<std::uint64_t> parse_seed(std::string_view text) {
    std::uint64_t seed = 0;
    const char* const end = text.data() + text.size();
    const auto [last, error] = std::from_chars(text.data(), end, seed);
    if (error != std::errc{} || last != end) {
        return std::nullopt;
    }
    return seed;
}

int run_generate(const std::vector<std::string_view>& args) {
    auto difficulty = sudoku::Difficulty::medium;
    std::optional<std::uint64_t> seed;

    for (std::size_t i = 1; i < args.size(); i += 2) {
        const std::string option(args[i]);
        if (option != "--difficulty" && option != "--seed") {
            return usage_error("unknown option '" + option + "'");
        }
        if (i + 1 == args.size()) {
            return usage_error(option + " needs a value");
        }
        const std::string value(args[i + 1]);
        if (option == "--difficulty") {
            const auto parsed = parse_difficulty(value);
            if (!parsed) {
                return usage_error("unknown difficulty '" + value + "'");
            }
            difficulty = *parsed;
        } else {
            seed = parse_seed(value);
            if (!seed) {
                return usage_error("seed must be an unsigned 64-bit integer, got '" + value + "'");
            }
        }
    }

    if (!seed) {
        std::random_device device;
        const std::uint64_t high = device();
        seed = (high << 32U) ^ device();
    }

    std::mt19937_64 rng(*seed);
    const sudoku::Puzzle puzzle = sudoku::generate(difficulty, rng);
    std::cout << puzzle.clues.pretty() << '\n'
              << "puzzle: " << puzzle.clues.to_string() << '\n'
              << "clues: " << puzzle.clues.clue_count() << '\n'
              << "seed: " << *seed << '\n';
    return 0;
}

int run_solve(const std::vector<std::string_view>& args) {
    if (args.size() != 2) {
        return usage_error("solve takes exactly one argument");
    }
    const auto board = sudoku::Board::parse(args[1]);
    if (!board) {
        return usage_error("puzzle must be 81 characters of digits or '.'");
    }
    if (!board->is_valid()) {
        std::cerr << "error: puzzle repeats a digit in a row, column or box\n";
        return kExitFailure;
    }
    const auto solution = sudoku::solve(*board);
    if (!solution) {
        std::cerr << "error: puzzle has no solution\n";
        return kExitFailure;
    }
    if (sudoku::count_solutions(*board, 2) > 1) {
        std::cerr << "warning: puzzle has more than one solution, showing one of them\n";
    }
    std::cout << solution->pretty() << '\n' << "solution: " << solution->to_string() << '\n';
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    const std::vector<std::string_view> args(argv + (argc > 0 ? 1 : 0), argv + argc);
    if (args.empty()) {
        return usage_error("missing command");
    }
    if (args[0] == "--help" || args[0] == "-h") {
        std::cout << kUsage;
        return 0;
    }
    if (args[0] == "generate") {
        return run_generate(args);
    }
    if (args[0] == "solve") {
        return run_solve(args);
    }
    return usage_error("unknown command '" + std::string(args[0]) + "'");
}
