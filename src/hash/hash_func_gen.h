#pragma once
#include <cstdint>
#include <string>

// HashFuncGen: generates a hash function h: U -> {0..2^32-1} by choosing a seed.
// Implementation: MurmurHash3_x86_32 (good distribution for strings).
class HashFuncGen {
public:
    explicit HashFuncGen(uint32_t seed = 0xB0F57EEu);

    uint32_t seed() const { return seed_; }

    // Hash a string to 32-bit value.
    uint32_t hash32(const std::string& s) const;

private:
    uint32_t seed_;
    static uint32_t murmur3_32(const uint8_t* data, size_t len, uint32_t seed);
};
