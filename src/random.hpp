#pragma once

#include <cstddef>
#include <cstdint>
#include <random>
#include <utility>

namespace sudoku::detail {

// std::shuffle and std::uniform_int_distribution differ between standard libraries,
// while the raw mt19937_64 sequence is fixed by the standard. These helpers keep a
// seed reproducible everywhere.

// Uniform value in [0, bound). Precondition: bound > 0.
inline std::uint64_t uniform_below(std::mt19937_64& rng, std::uint64_t bound) {
    // Rejecting the first (2^64 mod bound) values removes modulo bias.
    const std::uint64_t threshold = (std::uint64_t{0} - bound) % bound;
    std::uint64_t value = rng();
    while (value < threshold) {
        value = rng();
    }
    return value % bound;
}

// Fisher-Yates.
inline void shuffle(std::uint8_t* data, std::size_t size, std::mt19937_64& rng) {
    for (std::size_t i = size; i > 1; --i) {
        const auto j = static_cast<std::size_t>(uniform_below(rng, i));
        std::swap(data[i - 1], data[j]);
    }
}

}  // namespace sudoku::detail
