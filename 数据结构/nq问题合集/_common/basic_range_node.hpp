#pragma once

#include <algorithm>
#include "numeric.hpp"

namespace nq {

struct BasicRangeNode {
    static constexpr ll INF = std::numeric_limits<ll>::max();
    static constexpr ll NEG = std::numeric_limits<ll>::lowest();
    ll sum = 0, mx = NEG, mn = INF, g = 0;
    bool valid() const { return mn <= mx; }
};

struct BasicRangeData {
    ull sum = 0;
    ll mx = BasicRangeNode::NEG, mn = BasicRangeNode::INF;
    ull g = 0;
};

inline ull basic_gcd(ull a, ull b) {
    if (a == b || a == 1) return a;
    if (b == 1) return b;
    return std::gcd(a, b);
}

inline BasicRangeData constant_basic_range(ll v, int len) {
    return {ull(v) * ull(len), v, v, magnitude(v)};
}

template<bool NeedGcd = true>
inline BasicRangeData merge_basic_data(const BasicRangeData& a, const BasicRangeData& b) {
    return {a.sum + b.sum, std::max(a.mx, b.mx), std::min(a.mn, b.mn), NeedGcd ? basic_gcd(a.g, b.g) : 0};
}

inline BasicRangeNode decode_basic_data(const BasicRangeData& a) {
    return {from_bits(a.sum), a.mx, a.mn, from_bits(a.g)};
}

inline BasicRangeNode merge_basic_range(const BasicRangeNode& a, const BasicRangeNode& b) {
    if (!a.valid()) return b;
    if (!b.valid()) return a;
    // abs(LLONG_MIN) 保留无符号位型，合并时仍能与其他值约分。
    return {
        from_bits(ull(a.sum) + ull(b.sum)),
        std::max(a.mx, b.mx),
        std::min(a.mn, b.mn),
        from_bits(basic_gcd(magnitude(a.g), magnitude(b.g)))
    };
}

}  // namespace nq
