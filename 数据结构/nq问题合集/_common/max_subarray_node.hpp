#pragma once

#include <algorithm>
#include "numeric.hpp"

namespace nq {

struct MaxSubarrayNode {
    static constexpr ll NEG = std::numeric_limits<ll>::lowest();
    ll sum = 0, pref = NEG, suff = NEG, best = NEG;
    int len = 0;
};

struct MaxSubarrayData {
    ll sum, pref, suff, best;
};

template<class Summary>
inline MaxSubarrayData merge_max_subarray_data(const Summary& a, const Summary& b) {
    return {
        a.sum + b.sum,
        std::max(a.pref, a.sum + b.pref),
        std::max(b.suff, b.sum + a.suff),
        std::max(std::max(a.best, b.best), a.suff + b.pref)
    };
}

inline MaxSubarrayNode single_max_subarray(ll v) {
    return {v, v, v, v, 1};
}

inline MaxSubarrayData constant_max_subarray_data(ll v, int len) {
    ll sum = v * len;
    ll best = std::max(v, sum);
    return {sum, best, best, best};
}

inline MaxSubarrayNode constant_max_subarray(ll v, int len) {
    if (len == 0) return {};
    MaxSubarrayData data = constant_max_subarray_data(v, len);
    return {data.sum, data.pref, data.suff, data.best, len};
}

inline MaxSubarrayNode merge_max_subarray(const MaxSubarrayNode& a, const MaxSubarrayNode& b) {
    if (!a.len) return b;
    if (!b.len) return a;
    MaxSubarrayData c = merge_max_subarray_data(a, b);
    return {c.sum, c.pref, c.suff, c.best, a.len + b.len};
}

inline MaxSubarrayNode reverse_max_subarray(MaxSubarrayNode node) {
    std::swap(node.pref, node.suff);
    return node;
}

}  // namespace nq
