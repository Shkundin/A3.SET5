#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>
#include <limits>

// Compact array of fixed-width unsigned integers, packed into bytes.
// Used as an optional "Stage 4" memory optimization: registers are typically small (<= 32),
// so 6 bits per register is enough for 32-bit hashes.
class BitPackedArray {
public:
    BitPackedArray() : bits_(0), n_(0) {}
    BitPackedArray(uint32_t n, uint8_t bits) { reset(n, bits); }

    void reset(uint32_t n, uint8_t bits) {
        if (bits == 0 || bits > 32) throw std::invalid_argument("bits must be in [1,32]");
        bits_ = bits;
        n_ = n;
        uint64_t total_bits = uint64_t(n_) * uint64_t(bits_);
        uint64_t total_bytes = (total_bits + 7) / 8;
        data_.assign(static_cast<size_t>(total_bytes), 0);
    }

    uint32_t size() const { return n_; }
    uint8_t bits() const { return bits_; }
    size_t bytes() const { return data_.size(); }

    uint32_t get(uint32_t i) const {
        if (i >= n_) throw std::out_of_range("BitPackedArray index");
        uint64_t bitpos = uint64_t(i) * uint64_t(bits_);
        uint64_t bytepos = bitpos / 8;
        uint8_t offset = static_cast<uint8_t>(bitpos % 8);

        uint64_t value = 0;
        uint8_t need = bits_;
        uint8_t shift = 0;
        while (need > 0) {
            uint8_t b = data_[static_cast<size_t>(bytepos)];
            uint8_t take = static_cast<uint8_t>(std::min<uint8_t>(need, 8 - offset));
            uint8_t mask = static_cast<uint8_t>((1u << take) - 1u);
            uint8_t chunk = static_cast<uint8_t>((b >> offset) & mask);
            value |= (uint64_t(chunk) << shift);

            need = static_cast<uint8_t>(need - take);
            shift = static_cast<uint8_t>(shift + take);
            bytepos++;
            offset = 0;
        }
        return static_cast<uint32_t>(value);
    }

    void set(uint32_t i, uint32_t v) {
        if (i >= n_) throw std::out_of_range("BitPackedArray index");
        if (bits_ < 32 && v >= (1u << bits_)) throw std::invalid_argument("value too large for bit width");
        uint64_t bitpos = uint64_t(i) * uint64_t(bits_);
        uint64_t bytepos = bitpos / 8;
        uint8_t offset = static_cast<uint8_t>(bitpos % 8);

        uint8_t need = bits_;
        uint8_t shift = 0;
        while (need > 0) {
            uint8_t take = static_cast<uint8_t>(std::min<uint8_t>(need, 8 - offset));
            uint8_t mask = static_cast<uint8_t>((1u << take) - 1u);
            uint8_t chunk = static_cast<uint8_t>((v >> shift) & mask);

            uint8_t &b = data_[static_cast<size_t>(bytepos)];
            b = static_cast<uint8_t>(b & ~(mask << offset));
            b = static_cast<uint8_t>(b | (chunk << offset));

            need = static_cast<uint8_t>(need - take);
            shift = static_cast<uint8_t>(shift + take);
            bytepos++;
            offset = 0;
        }
    }

private:
    uint8_t bits_;
    uint32_t n_;
    std::vector<uint8_t> data_;
};
