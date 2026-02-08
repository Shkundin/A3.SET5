#include "stream/random_stream_gen.h"
#include <algorithm>
#include <stdexcept>

const std::string RandomStreamGen::kAlphabet =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789-";

RandomStreamGen::RandomStreamGen(uint64_t seed) : rng_(seed) {}

std::string RandomStreamGen::random_string(uint32_t max_len) {
    if (max_len == 0 || max_len > 30) max_len = 30;
    std::uniform_int_distribution<uint32_t> len_dist(1, max_len);
    std::uniform_int_distribution<size_t> ch_dist(0, kAlphabet.size() - 1);

    uint32_t len = len_dist(rng_);
    std::string s;
    s.reserve(len);
    for (uint32_t i = 0; i < len; ++i) {
        s.push_back(kAlphabet[ch_dist(rng_)]);
    }
    return s;
}

std::vector<std::string> RandomStreamGen::generate_stream(size_t n, uint32_t max_len) {
    std::vector<std::string> out;
    out.reserve(n);
    for (size_t i = 0; i < n; ++i) out.push_back(random_string(max_len));
    return out;
}

std::vector<size_t> RandomStreamGen::prefix_sizes(size_t n, double step) {
    if (step <= 0.0 || step > 1.0) throw std::invalid_argument("step must be in (0,1]");
    std::vector<size_t> sizes;
    // use rounding to nearest integer for each step
    double cur = step;
    while (cur < 1.0 - 1e-12) {
        size_t k = static_cast<size_t>(std::llround(cur * static_cast<double>(n)));
        k = std::max<size_t>(1, std::min<size_t>(k, n));
        if (sizes.empty() || sizes.back() != k) sizes.push_back(k);
        cur += step;
    }
    if (sizes.empty() || sizes.back() != n) sizes.push_back(n);
    std::sort(sizes.begin(), sizes.end());
    sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());
    return sizes;
}
