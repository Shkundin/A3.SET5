#pragma once
#include <cstdint>
#include <cstddef>
#include "util/bit_packed_array.h"

// Memory-optimized HLL:
// Stores registers in a packed bit array (default 6 bits/register).
// Estimator formula is the same; goal: reduced memory while keeping accuracy close.
class HyperLogLogPacked {
public:
    HyperLogLogPacked(uint8_t B, uint8_t reg_bits = 6);

    uint8_t B() const { return B_; }
    uint32_t m() const { return m_; }

    void reset();
    void add(uint32_t x);
    double estimate() const;

    size_t registers_bytes() const { return regs_.bytes(); }
    uint8_t reg_bits() const { return reg_bits_; }

private:
    uint8_t B_;
    uint32_t m_;
    uint8_t reg_bits_;
    BitPackedArray regs_;

    static double alpha_m(uint32_t m);
    static uint8_t rho(uint32_t w, uint8_t max_bits);
};
