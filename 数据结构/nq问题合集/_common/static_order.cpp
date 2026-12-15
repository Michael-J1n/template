#ifndef NQ_STATIC_ORDER_CPP
#define NQ_STATIC_ORDER_CPP

#include <bits/stdc++.h>
#include "numeric.hpp"
using namespace std;

/*
StaticRangeOrder：离散化 + Wavelet Matrix，支持 kth、下中位数与值域计数。
下标从 0 开始，区间 [l,r] 两端包含，k 从 1 开始。
离散化 O(n log n)，建矩阵 O(n log V)，查询 O(log V)，V 为不同值个数。
*/

struct StaticRangeOrder {
    using ll = long long;

    struct WaveletMatrix {
        struct Slice {
            int l, r, ones_l, ones_r;
        };

        int K = 0, sigma = 0;
        size_t stride = 0;
        vector<int> z, prefix;
        vector<uint64_t> bits;

        WaveletMatrix() = default;
        WaveletMatrix(const vector<int>& a, int values) { init(a, values); }

        void init(const vector<int>& a, int values) {
            int n = nq::index_size(a.size());
            sigma = values;
            K = sigma > 1 ? numeric_limits<unsigned>::digits - __builtin_clz(unsigned(sigma - 1)) : 0;
            z.resize(K);
            stride = (size_t(n) + 63) / 64 + 1;
            prefix.resize(size_t(K) * stride);
            bits.resize(size_t(K) * stride);
            if (K == 0) return;

            vector<int> cur = a, next(n);
            for (int d = 0; d < K; ++d) {
                int bit = K - 1 - d;
                int ones = 0;
                size_t cell = size_t(d) * stride;
                for (int first = 0; first < n;) {
                    int len = min(64, n - first);
                    uint64_t word = 0;
                    for (int i = 0; i < len; ++i) {
                        word |= uint64_t((cur[first + i] >> bit) & 1) << i;
                    }
                    prefix[cell] = ones;
                    bits[cell++] = word;
                    ones += popcount(word);
                    first += len;
                }
                prefix[cell] = ones;
                bits[cell] = 0;

                z[d] = n - ones;
                int zero = 0, one = z[d];
                for (int x : cur) {
                    if ((x >> bit) & 1) next[one++] = x;
                    else next[zero++] = x;
                }
                cur.swap(next);
            }
        }

        int kth(int l, int r, int k) const {
            int result = 0;
            for (int d = 0; d < K; ++d) {
                auto [left, right] = rank(d, l, r);
                int zeros = (r - l) - (right - left);
                if (k <= zeros) {
                    l -= left;
                    r -= right;
                } else {
                    k -= zeros;
                    result |= 1 << (K - 1 - d);
                    l = z[d] + left;
                    r = z[d] + right;
                }
            }
            return result;
        }

        int kth(Slice* first, Slice* last, int k) const {
            int result = 0;
            for (int d = 0; d < K; ++d) {
                ll zeros = 0;
                for (Slice* part = first; part != last; ++part) {
                    auto [left, right] = rank(d, part->l, part->r);
                    part->ones_l = left;
                    part->ones_r = right;
                    zeros += (part->r - part->l) - (right - left);
                }
                if (k <= zeros) {
                    for (Slice* part = first; part != last; ++part) {
                        part->l -= part->ones_l;
                        part->r -= part->ones_r;
                    }
                } else {
                    k -= static_cast<int>(zeros);
                    result |= 1 << (K - 1 - d);
                    for (Slice* part = first; part != last; ++part) {
                        part->l = z[d] + part->ones_l;
                        part->r = z[d] + part->ones_r;
                    }
                }
            }
            return result;
        }

        int count_less_id(int l, int r, int x) const {
            if (l >= r || x <= 0) return 0;
            if (x >= sigma) return r - l;
            return count_less_from(0, l, r, x);
        }

        int count_id_range(int l, int r, int lo, int hi) const {
            if (l >= r || lo >= hi) return 0;
            if (lo <= 0) return count_less_id(l, r, hi);
            if (hi >= sigma) return r - l - count_less_id(l, r, lo);
            int split = K - 1 - (31 - __builtin_clz(unsigned(lo ^ hi)));
            for (int d = 0; d < split && l < r; ++d) {
                auto [left, right] = rank(d, l, r);
                if ((lo >> (K - 1 - d)) & 1) {
                    l = z[d] + left;
                    r = z[d] + right;
                } else {
                    l -= left;
                    r -= right;
                }
            }
            if (l == r) return 0;
            auto [left, right] = rank(split, l, r);
            int zero_l = l - left, zero_r = r - right;
            int base = z[split];
            return zero_r - zero_l - count_less_from(split + 1, zero_l, zero_r, lo) +
                   count_less_from(split + 1, base + left, base + right, hi);
        }

        int count_id(int l, int r, int x) const {
            for (int d = 0; d < K && l != r; ++d) {
                auto [left, right] = rank(d, l, r);
                if ((x >> (K - 1 - d)) & 1) {
                    l = z[d] + left;
                    r = z[d] + right;
                } else {
                    l -= left;
                    r -= right;
                }
            }
            return r - l;
        }

        template<class Emit>
        void frequencies(int d, int l, int r, int value, Emit&& emit) const {
            if (l >= r) return;
            if (d == K) {
                emit(value, r - l);
                return;
            }
            auto [left, right] = rank(d, l, r);
            frequencies(d + 1, l - left, r - right, value, emit);
            frequencies(d + 1, z[d] + left, z[d] + right, value | (1 << (K - 1 - d)), emit);
        }

        ll count_pairs_greater(int d, int l1, int r1, int l2, int r2) const {
            if (l1 >= r1 || l2 >= r2 || d == K) return 0;
            auto [left1, right1] = rank(d, l1, r1);
            auto [left2, right2] = rank(d, l2, r2);
            // Within a shared prefix, every first-piece one beats every second-piece zero.
            ll result = ll(right1 - left1) * ((r2 - l2) - (right2 - left2));
            result += count_pairs_greater(d + 1, l1 - left1, r1 - right1, l2 - left2, r2 - right2);
            result += count_pairs_greater(d + 1, z[d] + left1, z[d] + right1,
                                         z[d] + left2, z[d] + right2);
            return result;
        }

        pair<int, int> rank(int d, int l, int r) const {
            size_t row = size_t(d) * stride;
            return {rank_at(row, l), rank_at(row, r)};
        }

    private:
        static int popcount(uint64_t word) {
#if defined(__x86_64__) && !defined(__POPCNT__)
            word -= (word >> 1) & 0x5555555555555555ULL;
            word = (word & 0x3333333333333333ULL) + ((word >> 2) & 0x3333333333333333ULL);
            word = (word + (word >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
            return int((word * 0x0101010101010101ULL) >> 56);
#else
            return __builtin_popcountll(word);
#endif
        }

        int rank_at(size_t row, int p) const {
            size_t cell = row + (unsigned(p) >> 6);
            uint64_t mask = (uint64_t(1) << (p & 63)) - 1;
            return prefix[cell] + popcount(bits[cell] & mask);
        }

        int count_less_from(int d, int l, int r, int x) const {
            int result = 0;
            for (; d < K && l < r; ++d) {
                auto [left, right] = rank(d, l, r);
                if ((x >> (K - 1 - d)) & 1) {
                    result += (r - l) - (right - left);
                    l = z[d] + left;
                    r = z[d] + right;
                } else {
                    l -= left;
                    r -= right;
                }
            }
            return result;
        }
    };

    int n = 0;
    vector<ll> vals;
    WaveletMatrix wm;

    StaticRangeOrder() = default;
    StaticRangeOrder(const vector<ll>& nums) { init(nums); }

    void init(const vector<ll>& nums) {
        n = nq::index_size(nums.size());
        vals = nums;
        sort(vals.begin(), vals.end());
        vals.erase(unique(vals.begin(), vals.end()), vals.end());
        if (vals.size() < vals.capacity() / 2) vals.shrink_to_fit();
        consecutive = !vals.empty() && nq::ull(vals.back()) - nq::ull(vals.front()) == vals.size() - 1;
        symbols.resize(n);
        if (consecutive) {
            for (int i = 0; i < n; ++i) symbols[i] = int(nq::ull(nums[i]) - nq::ull(vals.front()));
        } else {
            for (int i = 0; i < n; ++i) {
                symbols[i] = static_cast<int>(lower_bound(vals.begin(), vals.end(), nums[i]) - vals.begin());
            }
        }
        wm.init(symbols, static_cast<int>(vals.size()));
    }

    bool norm(int& l, int& r) const {
        l = max(l, 0);
        r = min(r, n - 1);
        return l <= r;
    }

    ll at(int p) const { return p >= 0 && p < n ? vals[symbols[p]] : 0; }

    ll kth_smallest(int l, int r, int k) const {
        if (!norm(l, r) || k < 1 || k > r - l + 1) return 0;
        return l == r ? at(l) : vals[wm.kth(l, r + 1, k)];
    }

    // Descend all intervals at once, preserving each interval's multiplicities.
    template<class Ranges>
    ll kth_smallest(const Ranges& intervals, int k) const {
        if (k < 1) return 0;
        constexpr size_t room = 2 * numeric_limits<int>::digits + 1;
        array<WaveletMatrix::Slice, room> local;
        vector<WaveletMatrix::Slice> parts;
        size_t used = 0;
        ll len = 0;
        for (auto [l, r] : intervals) {
            if (!norm(l, r)) continue;
            len += r - l + 1;
            WaveletMatrix::Slice part{l, r + 1, 0, 0};
            if (used < room) local[used++] = part;
            else {
                if (parts.empty()) parts.assign(local.begin(), local.end());
                parts.push_back(part);
            }
        }
        if (k > len) return 0;
        auto first = parts.empty() ? local.data() : parts.data();
        auto last = first + (parts.empty() ? used : parts.size());
        if (last == first + 1) return vals[wm.kth(first->l, first->r, k)];
        if (len <= 64 && wm.K >= 10) {
            array<int, 64> values;
            auto out = values.begin();
            for (auto part = first; part != last; ++part) {
                out = copy(symbols.begin() + part->l, symbols.begin() + part->r, out);
            }
            nth_element(values.begin(), values.begin() + k - 1, out);
            return vals[values[k - 1]];
        }
        return vals[wm.kth(first, last, k)];
    }

    ll kth_largest(int l, int r, int k) const {
        if (!norm(l, r)) return 0;
        int len = r - l + 1;
        if (k < 1 || k > len) return 0;
        return len == 1 ? at(l) : vals[wm.kth(l, r + 1, len - k + 1)];
    }

    ll median(int l, int r) const {
        if (!norm(l, r)) return 0;
        int len = r - l + 1;
        return len == 1 ? at(l) : vals[wm.kth(l, r + 1, len / 2 + len % 2)];
    }

    int count_le(int l, int r, ll x) const {
        if (!norm(l, r)) return 0;
        return l == r ? at(l) <= x : wm.count_less_id(l, r + 1, upper_id(x));
    }

    int count_lt(int l, int r, ll x) const {
        if (!norm(l, r)) return 0;
        return l == r ? at(l) < x : wm.count_less_id(l, r + 1, lower_id(x));
    }

    int count_less(int l, int r, ll x) const { return count_lt(l, r, x); }

    int count_eq(int l, int r, ll x) const {
        if (!norm(l, r)) return 0;
        if (l == r) return at(l) == x;
        int id = lower_id(x);
        if (id == wm.sigma || vals[id] != x) return 0;
        return wm.count_id(l, r + 1, id);
    }

    int count_between(int l, int r, ll lo, ll hi) const {
        if (lo > hi) return 0;
        if (lo == hi) return count_eq(l, r, lo);
        if (!norm(l, r)) return 0;
        if (l == r) return lo <= at(l) && at(l) <= hi;
        return wm.count_id_range(l, r + 1, lower_id(lo), upper_id(hi));
    }

    pair<ll, ll> range_minmax(int l, int r) const {
        if (!norm(l, r)) return {LLONG_MAX, LLONG_MIN};
        return {vals[wm.kth(l, r + 1, 1)], vals[wm.kth(l, r + 1, r - l + 1)]};
    }

    template<class Emit>
    void for_each_value(int l, int r, Emit&& emit) const {
        if (!norm(l, r)) return;
        for (int p = l; p <= r; ++p) emit(vals[symbols[p]]);
    }

    template<class Emit>
    void visit_frequencies(int l, int r, Emit&& emit) const {
        if (!norm(l, r)) return;
        wm.frequencies(0, l, r + 1, 0, [&](int id, int count) { emit(vals[id], count); });
    }

    ll count_pairs_greater(int l1, int r1, int l2, int r2) const {
        if (!norm(l1, r1) || !norm(l2, r2)) return 0;
        return wm.count_pairs_greater(0, l1, r1 + 1, l2, r2 + 1);
    }

private:
    vector<int> symbols;
    bool consecutive = false;

    int lower_id(ll x) const {
        if (consecutive) {
            if (x <= vals.front()) return 0;
            if (x > vals.back()) return wm.sigma;
            return int(nq::ull(x) - nq::ull(vals.front()));
        }
        return static_cast<int>(lower_bound(vals.begin(), vals.end(), x) - vals.begin());
    }

    int upper_id(ll x) const {
        if (consecutive) {
            if (x < vals.front()) return 0;
            if (x >= vals.back()) return wm.sigma;
            return int(nq::ull(x) - nq::ull(vals.front())) + 1;
        }
        return static_cast<int>(upper_bound(vals.begin(), vals.end(), x) - vals.begin());
    }
};

#endif
