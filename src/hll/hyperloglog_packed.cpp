#include "hll/hyperloglog_packed.h"
#include <cmath>
#include <algorithm>

HyperLogLogPacked::HyperLogLogPacked(uint8_t B, uint8_t reg_bits)
    : B_(B), m_(1u << B), reg_bits_(reg_bits), regs_(m_, reg_bits_) {}

void HyperLogLogPacked::reset() {
    regs_.reset(m_, reg_bits_);
}

uint8_t HyperLogLogPacked::rho(uint32_t w, uint8_t max_bits) {
    if (w == 0) return static_cast<uint8_t>(max_bits + 1);
    uint32_t shifted = w << (32 - max_bits);
    uint8_t lz2 = static_cast<uint8_t>(__builtin_clz(shifted));
    return static_cast<uint8_t>(lz2 + 1);
}

void HyperLogLogPacked::add(uint32_t x) {
    uint32_t idx = x >> (32 - B_);
    uint32_t w = (x << B_);
    uint8_t r = rho(w >> B_, static_cast<uint8_t>(32 - B_));
    uint32_t cur = regs_.get(idx);
    if (r > cur) regs_.set(idx, r);
}

double HyperLogLogPacked::alpha_m(uint32_t m) {
    if (m == 16) return 0.673;
    if (m == 32) return 0.697;
    if (m == 64) return 0.709;
    return 0.7213 / (1.0 + 1.079 / static_cast<double>(m));
}

double HyperLogLogPacked::estimate() const {
    const double alpha = alpha_m(m_);
    double sum = 0.0;
    uint32_t zeros = 0;
    for (uint32_t i = 0; i < m_; ++i) {
        uint32_t v = regs_.get(i);
        sum += std::ldexp(1.0, -static_cast<int>(v));
        if (v == 0) zeros++;
    }
    double E = alpha * static_cast<double>(m_) * static_cast<double>(m_) / sum;

    if (E <= 2.5 * static_cast<double>(m_) && zeros > 0) {
        E = static_cast<double>(m_) * std::log(static_cast<double>(m_) / static_cast<double>(zeros));
    } else if (E > (1.0 / 30.0) * 4294967296.0) {
        E = -4294967296.0 * std::log(1.0 - (E / 4294967296.0));
    }
    return E;
}
