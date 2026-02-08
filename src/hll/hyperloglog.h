#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>

class HyperLogLog {
public:
    explicit HyperLogLog(uint8_t B);

    uint8_t B() const { return B_; }
    uint32_t m() const { return m_; }

    void reset();

    // Insert 32-bit hash value.
    void add(uint32_t x);

    // Estimate cardinality.
    double estimate() const;

    // Approx memory usage in bytes (register storage only).
    size_t registers_bytes() const { return registers_.size(); }

private:
    uint8_t B_;
    uint32_t m_;
    std::vector<uint8_t> registers_;

    static double alpha_m(uint32_t m);
    static uint8_t rho(uint32_t w, uint8_t max_bits);
};
