#pragma once
#include <cstdint>
#include <random>
#include <string>
#include <vector>

// RandomStreamGen: generates a stream S of random strings length <= 30.
// Alphabet: A-Z, a-z, 0-9, '-'.
// Supports splitting the stream into parts (step fraction) to model time t.
class RandomStreamGen {
public:
    explicit RandomStreamGen(uint64_t seed = 123456789ULL);

    // Generate a full stream of N strings.
    std::vector<std::string> generate_stream(size_t n, uint32_t max_len = 30);

    // Produce prefix sizes: for step=0.05 gives 5%,10%,...,100% of n.
    static std::vector<size_t> prefix_sizes(size_t n, double step);

private:
    std::mt19937_64 rng_;
    static const std::string kAlphabet;
    std::string random_string(uint32_t max_len);
};
