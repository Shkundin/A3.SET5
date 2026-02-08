#include "hll/hyperloglog.h"
#include <cmath>
#include <algorithm>

HyperLogLog::HyperLogLog(uint8_t B) : B_(B), m_(1u << B), registers_(m_, 0) {}

void HyperLogLog::reset() {
    std::fill(registers_.begin(), registers_.end(), 0);
}

// Count leading zeros in w within (32-B) bits + 1.
uint8_t HyperLogLog::rho(uint32_t w, uint8_t max_bits) {
    // max_bits <= 32
    if (w == 0) return static_cast<uint8_t>(max_bits + 1);
    // count leading zeros in 32-bit, then adjust to max_bits domain
    // __builtin_clz counts in 32 bits. We want leading zeros in the high bits of w (already aligned),
    // but our w lives in the lowest max_bits bits. Equivalent: count leading zeros after shifting left.
    // Here we instead compute position of highest 1-bit in max_bits window.
    uint32_t shifted = w << (32 - max_bits);
    uint8_t lz2 = static_cast<uint8_t>(__builtin_clz(shifted));
    return static_cast<uint8_t>(lz2 + 1);
}

void HyperLogLog::add(uint32_t x) {
    uint32_t idx = x >> (32 - B_);           // first B bits
    uint32_t w = (x << B_);                  // remaining bits shifted to MSB
    uint8_t r = rho(w >> B_, static_cast<uint8_t>(32 - B_)); // compute in remaining bits domain
    registers_[idx] = std::max<uint8_t>(registers_[idx], r);
}

double HyperLogLog::alpha_m(uint32_t m) {
    // standard constants from HLL paper
    if (m == 16) return 0.673;
    if (m == 32) return 0.697;
    if (m == 64) return 0.709;
    return 0.7213 / (1.0 + 1.079 / static_cast<double>(m));
}

double HyperLogLog::estimate() const {
    const double alpha = alpha_m(m_);
    double sum = 0.0;
    uint32_t zeros = 0;
    for (uint32_t i = 0; i < m_; ++i) {
        sum += std::ldexp(1.0, -static_cast<int>(registers_[i])); // 2^{-M[i]}
        if (registers_[i] == 0) zeros++;
    }
    double E = alpha * static_cast<double>(m_) * static_cast<double>(m_) / sum;

    // small-range correction (Linear Counting) and large-range correction
    // This is part of the canonical HLL estimator and usually improves accuracy for small n.
    if (E <= 2.5 * static_cast<double>(m_) && zeros > 0) {
        E = static_cast<double>(m_) * std::log(static_cast<double>(m_) / static_cast<double>(zeros));
    } else if (E > (1.0 / 30.0) * 4294967296.0) {
        // Large range correction (near 2^32)
        E = -4294967296.0 * std::log(1.0 - (E / 4294967296.0));
    }
    return E;
}
