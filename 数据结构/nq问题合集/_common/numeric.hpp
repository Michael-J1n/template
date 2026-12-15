#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace nq {

using ll = long long;
using ull = unsigned long long;

inline int index_size(std::size_t n) {
    if (n >= std::size_t(std::numeric_limits<int>::max())) {
        throw std::length_error("too many elements for int indices");
    }
    return int(n);
}

inline ull magnitude(ll x) {
    return x < 0 ? ull(0) - ull(x) : ull(x);
}

// Decode the 64-bit residue without a narrowing unsigned-to-signed conversion.
inline ll from_bits(ull x) {
    constexpr ull hi = ull(std::numeric_limits<ll>::max());
    return x <= hi ? ll(x) : -1 - ll(~x);
}

inline ll midpoint(ll lo, ll hi) {
    return lo + ll((ull(hi) - ull(lo)) >> 1);
}

inline uint64_t hash64(uint64_t x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline const uint64_t hash_seed =
    uint64_t(std::chrono::steady_clock::now().time_since_epoch().count());

struct Hash64 {
    std::size_t operator()(ll value) const {
        return hash64(uint64_t(value) + hash_seed);
    }
};

}  // namespace nq
