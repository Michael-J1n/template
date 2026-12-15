#ifndef NQ_STATIC_MAX_SUBARRAY_CPP
#define NQ_STATIC_MAX_SUBARRAY_CPP

#include <bits/stdc++.h>
#include "max_subarray_node.hpp"
#include "static_block_index.hpp"
using namespace std;

/*
StaticMaxSubarray：静态区间最大非空子段和，0-based，闭区间 [l,r]。
Chen–Chao 候选端点加分块 RMQ。预处理和空间 O(n)，查询 O(1)。
当前缀或候选和超出 ll 时沿用不交稀疏表，预处理和空间 O(n log n)。
*/

struct StaticMaxSubarray {
    using ll = long long;
    using ull = nq::ull;
    using Node = nq::MaxSubarrayNode;
    static constexpr ll NEG = Node::NEG;

private:
    template<class T>
    struct Entry {
        T pref, suff, best;
    };

    int n = 0;
    vector<ll> pre;
    enum class Index { Nonnegative, Nonpositive, Candidates, Sparse };
    Index kind = Index::Nonnegative;
    nq::StaticExtremeIndex<true> maximum, best_end;
    nq::StaticExtremeIndex<false> minimum;
    vector<int> partner;
    vector<ll> score;
    array<size_t, 32> offset{};
    variant<vector<Entry<int16_t>>, vector<Entry<int32_t>>, vector<Entry<ll>>> st;

    bool norm(int& l, int& r) const {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r;
    }
    ll sum(int from, int to) const { return nq::from_bits(ull(pre[to]) - ull(pre[from])); }
    ll value(int i) const { return sum(i, i + 1); }
    template<class T>
    void build_sparse(const vector<ll>& a) {
        using Row = vector<Entry<T>>;
        Row* table = get_if<Row>(&st);
        if (!table) table = &st.emplace<Row>();
        int levels = n <= 1 ? 1 : 32 - __builtin_clz(unsigned(n - 1));
        offset[1] = 0;
        for (int k = 1; k < levels; ++k) {
            size_t half = size_t(1) << k, tail = size_t(n) & (half * 2 - 1);
            // 不足一个分界的尾部永远不会被这一层查询访问。
            offset[k + 1] = offset[k] + (tail <= half ? size_t(n) - tail : size_t(n));
        }
        table->resize(offset[levels]);
        for (int k = 1; k < levels; ++k) {
            size_t half = size_t(1) << k, span = half * 2;
            Entry<T>* cur = table->data() + offset[k];
            for (size_t l = 0; l + half < a.size(); l += span) {
                size_t mid = l + half, r = min(l + span, a.size());
                ll v = a[mid - 1], total = v;
                Entry<ll> left{v, v, v};
                cur[mid - 1] = {T(v), T(v), T(v)};
                for (size_t i = mid - 1; i > l;) {
                    v = a[--i];
                    total += v;
                    left.pref = max(v, v + left.pref);
                    left.suff = max(left.suff, total);
                    left.best = max(left.best, left.pref);
                    cur[i] = {T(left.pref), T(left.suff), T(left.best)};
                }
                v = a[mid];
                total = v;
                Entry<ll> right{v, v, v};
                cur[mid] = {T(v), T(v), T(v)};
                for (size_t i = mid + 1; i < r; ++i) {
                    v = a[i];
                    total += v;
                    right.pref = max(right.pref, total);
                    right.suff = max(v, right.suff + v);
                    right.best = max(right.best, right.suff);
                    cur[i] = {T(right.pref), T(right.suff), T(right.best)};
                }
            }
        }
    }
    template<class Fold>
    auto sparse_fold(int l, int r, int k, Fold fold) const {
        size_t start = offset[k];
        return visit([&](const auto& table) {
            const auto* base = table.data() + start;
            return fold(base[l], base[r]);
        }, st);
    }

    void build_candidates() {
        auto prefix = [this](int i) { return pre[i]; };
        maximum.init(n + 1, prefix);
        minimum.init(n + 1, prefix);
        partner.resize(size_t(n) + 1);
        score.resize(n);

        // Previous prefix >= pre[i] bounds the candidate segment. First
        // store the links of that monotone stack, then replace them by RMQs.
        partner[0] = -1;
        for (int i = 1; i <= n; ++i) {
            int j = i - 1;
            while (j >= 0 && pre[j] < pre[i]) j = partner[j];
            partner[i] = j;
        }
        for (int i = 1; i <= n; ++i) {
            int j = minimum.index(partner[i] + 1, i, prefix);
            partner[i] = j;
            // If this endpoint has no positive candidate, its own value
            // also answers queries entirely in nonpositive values.
            score[i - 1] = sum(j == i ? i - 1 : j, i);
        }
        best_end.init(n, [this](int i) { return score[i]; });
    }

    ll candidate_best(int l, int r) const {
        auto eval = [this](int i) { return score[i]; };
        int x = best_end.index(l, r, eval);
        if (partner[x + 1] >= l) return score[x];
        // Chen–Chao: if the best candidate starts outside the range, the
        // answer either ends at x or is the best candidate to its right.
        int start = minimum.index(l, x, [this](int i) { return pre[i]; });
        ll best = sum(start, x + 1);
        if (x < r) best = max(best, score[best_end.index(x + 1, r, eval)]);
        return best;
    }

    ll maximum_value(int l, int r) const {
        auto key = [this](int i) { return value(i); };
        return key(maximum.index(l, r, key));
    }

public:
    StaticMaxSubarray() = default;
    StaticMaxSubarray(const vector<ll>& a) { init(a); }

    Node empty() const { return {}; }
    Node single(ll v) const { return nq::single_max_subarray(v); }
    Node merge(const Node& a, const Node& b) const { return nq::merge_max_subarray(a, b); }

    void init(const vector<ll>& a) {
        n = nq::index_size(a.size());
        pre.resize(size_t(n) + 1);
        pre[0] = 0;
        ll low = 0, high = 0;
        bool positive = false, negative = false, fits = true;
        for (int i = 0; i < n; ++i) {
            ll v = a[i], before = pre[i];
            ll after = nq::from_bits(ull(before) + ull(v));
            pre[i + 1] = after;
            positive |= v > 0;
            negative |= v < 0;
            fits &= v < 0 ? after <= before : after >= before;
            low = min(low, after);
            fits &= ull(after) - ull(low) <= ull(LLONG_MAX);
        }

        if (!positive || !negative || !fits) {
            minimum = {};
            best_end = {};
            partner = vector<int>{};
            score = vector<ll>{};
        }
        if (!fits || !positive || !negative) maximum = {};
        if (fits || !positive || !negative) st = vector<Entry<int16_t>>{};

        if (!negative) {
            kind = Index::Nonnegative;
            return;
        }
        if (!positive) {
            kind = Index::Nonpositive;
            maximum.init(n, [&](int i) { return a[i]; });
            return;
        }
        if (fits) {
            kind = Index::Candidates;
            build_candidates();
            return;
        }

        // The original table compares local sums, so it can also answer
        // valid subranges when signed global prefix comparisons would wrap.
        kind = Index::Sparse;
        low = 0;
        bool fits_16 = true;
        for (ll v : a) {
            if (v < INT32_MIN || v > INT32_MAX) {
                build_sparse<ll>(a);
                return;
            }
            low = min(0LL, low + v);
            high = max(0LL, high + v);
            if (low < INT32_MIN || high > INT32_MAX) {
                build_sparse<ll>(a);
                return;
            }
            fits_16 &= low >= INT16_MIN && high <= INT16_MAX;
        }
        if (fits_16) build_sparse<int16_t>(a);
        else build_sparse<int32_t>(a);
    }
    Node query(int l, int r) const {
        if (!norm(l, r)) return {};
        if (l == r) return single(value(l));
        if (r - l == 1) return merge(single(value(l)), single(value(r)));
        if (kind == Index::Nonnegative) {
            ll total = sum(l, r + 1);
            return {total, total, total, total, r - l + 1};
        }
        if (kind == Index::Nonpositive) {
            return {sum(l, r + 1), value(l), value(r), maximum_value(l, r), r - l + 1};
        }
        if (kind == Index::Candidates) {
            auto prefix = [this](int i) { return pre[i]; };
            int end = maximum.index(l + 1, r + 1, prefix);
            int start = minimum.index(l, r, prefix);
            return {sum(l, r + 1), sum(l, end), sum(start, r + 1), candidate_best(l, r), r - l + 1};
        }
        int k = 31 - __builtin_clz(unsigned(l ^ r));
        int mid = (r >> k) << k;
        ll left_sum = sum(l, mid), right_sum = sum(mid, r + 1);
        return sparse_fold(l, r, k, [=](const auto& x, const auto& y) -> Node {
            return {
                left_sum + right_sum,
                max(ll(x.pref), left_sum + y.pref),
                max(ll(y.suff), x.suff + right_sum),
                max(ll(max(x.best, y.best)), ll(x.suff) + y.pref),
                r - l + 1
            };
        });
    }
    ll range_max_subarray(int l, int r) const {
        if (!norm(l, r)) return NEG;
        if (l == r) return value(l);
        if (r - l == 1) return max(max(value(l), value(r)), sum(l, r + 1));
        if (kind == Index::Nonnegative) return sum(l, r + 1);
        if (kind == Index::Nonpositive) return maximum_value(l, r);
        if (kind == Index::Candidates) return candidate_best(l, r);
        int k = 31 - __builtin_clz(unsigned(l ^ r));
        return sparse_fold(l, r, k, [](const auto& a, const auto& b) {
            return max(ll(max(a.best, b.best)), ll(a.suff) + b.pref);
        });
    }
};

#endif
