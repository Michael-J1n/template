#ifndef NQ_STATIC_BASIC_CPP
#define NQ_STATIC_BASIC_CPP

#include <bits/stdc++.h>
#include "basic_range_node.hpp"
#include "static_block_index.hpp"
using namespace std;

/*
StaticRangeBasic：静态数组 + 区间 sum/max/min/gcd，0-based，闭区间 [l,r]。
前缀和、块内单调栈掩码、块间稀疏表、每个右端点的 GCD 变化表。
静态查询 O(1)。较小的稀疏表直接建表，超出容量阈值时采用线性空间索引。
*/

struct StaticRangeBasic {
    using ll = long long;
    using ull = nq::ull;
    using Node = nq::BasicRangeNode;
    static constexpr ll INF = Node::INF;

private:
    template<class U>
    struct Change {
        int first;
        U gcd;
    };

    template<class T>
    struct Dense {
        struct Pair {
            T mx, mn;
        };
        using U = make_unsigned_t<T>;

        vector<Pair> extrema;
        vector<U> divisors;
        U common_gcd = 0;

        static size_t row(int n, int k) {
            return size_t(k - 1) * (size_t(n) + 1) - ((size_t(1) << k) - 2);
        }
        void build(int n, const vector<ll>& a) {
            int levels = n ? 32 - __builtin_clz(unsigned(n)) : 0;
            extrema.resize(levels >= 2 ? row(n, levels) : 0);
            divisors.clear();
            for (int i = 1; i < n; ++i) extrema[i - 1] = {T(max(a[i - 1], a[i])), T(min(a[i - 1], a[i]))};
            for (int k = 2; k < levels; ++k) {
                int span = 1 << k, half = span / 2;
                Pair* cur = extrema.data() + row(n, k);
                const Pair* prev = extrema.data() + row(n, k - 1);
                for (int i = 0; i <= n - span; ++i) {
                    cur[i] = {max(prev[i].mx, prev[i + half].mx), min(prev[i].mn, prev[i + half].mn)};
                }
            }
            for (int k = 1; k < levels; ++k) {
                int span = 1 << k, half = span / 2;
                size_t start = row(n, k);
                divisors.resize(start + n - span + 1);
                U* cur = divisors.data() + start;
                if (k == 1) {
                    for (int i = 0; i < n - 1; ++i) {
                        cur[i] = U(nq::basic_gcd(nq::magnitude(a[i]), nq::magnitude(a[i + 1])));
                    }
                } else {
                    const U* prev = divisors.data() + row(n, k - 1);
                    for (int i = 0; i <= n - span; ++i) cur[i] = U(nq::basic_gcd(prev[i], prev[i + half]));
                }
                common_gcd = cur[0];
                if (all_of(cur + 1, cur + n - span + 1, [&](U value) { return value == common_gcd; })) {
                    divisors.resize(start);
                    break;
                }
            }
        }
    };

    int n = 0;
    vector<ull> pre;
    nq::StaticExtremeIndex<true> maximum;
    nq::StaticExtremeIndex<false> minimum;
    vector<size_t> offsets;
    variant<vector<Change<uint16_t>>, vector<Change<uint32_t>>, vector<Change<ull>>> changes;
    variant<monostate, Dense<int16_t>, Dense<int32_t>, Dense<ll>> dense;

    template<class T>
    bool build_dense(const vector<ll>& a) {
        int levels = n ? 32 - __builtin_clz(unsigned(n)) : 0;
        // Bound the size of the dense extrema and GCD rows.
        constexpr size_t budget = 32u << 20;
        size_t cells = levels >= 2 ? Dense<T>::row(n, levels) : 0;
        if (cells > budget / (3 * sizeof(T))) return false;
        auto* index = get_if<Dense<T>>(&dense);
        if (!index) index = &dense.emplace<Dense<T>>();
        index->build(n, a);
        maximum = {};
        minimum = {};
        offsets = vector<size_t>{};
        changes = vector<Change<uint16_t>>{};
        return true;
    }

    template<bool NeedMax, bool NeedMin, bool NeedGcd>
    Node dense_query(int l, int r, ll sum = 0) const {
        int k = 31 - __builtin_clz(unsigned(r - l + 1));
        size_t base = Dense<int16_t>::row(n, k);
        int last = r - (1 << k) + 1;
        return visit([&](const auto& index) -> Node {
            using Table = decay_t<decltype(index)>;
            Node out;
            out.sum = sum;
            if constexpr (!is_same_v<Table, monostate>) {
                if constexpr (NeedMax) out.mx = max(index.extrema[base + l].mx, index.extrema[base + last].mx);
                if constexpr (NeedMin) out.mn = min(index.extrema[base + l].mn, index.extrema[base + last].mn);
                if constexpr (NeedGcd) {
                    ull g = base < index.divisors.size()
                        ? nq::basic_gcd(index.divisors[base + l], index.divisors[base + last]) : index.common_gcd;
                    out.g = nq::from_bits(g);
                }
            }
            return out;
        }, dense);
    }

    ll value(int i) const { return nq::from_bits(pre[i + 1] - pre[i]); }

    template<class U>
    void build_gcd(const vector<ll>& a) {
        using Table = vector<Change<U>>;
        Table* table = get_if<Table>(&changes);
        if (!table) table = &changes.emplace<Table>();
        table->clear();
        offsets.resize(size_t(n) + 1);
        offsets[0] = 0;
        ull previous = 0;
        for (int i = 0; i < n; ++i) {
            ull current = nq::magnitude(a[i]);
            ull gcd = current;
            auto extend = [&](int first, ull g) {
                ull next = nq::basic_gcd(gcd, g);
                if (next == gcd) return;
                table->push_back({first, U(next)});
                gcd = next;
            };
            if (i && gcd != 1) {
                extend(i - 1, previous);
                for (size_t j = offsets[i - 1]; j < offsets[i] && gcd != 1; ++j) {
                    Change<U> old = (*table)[j];
                    extend(old.first, old.gcd);
                }
            }
            offsets[i + 1] = table->size();
            previous = current;
        }
    }

    ull gcd_at(int l, int r) const {
        size_t start = offsets[r], end = offsets[r + 1];
        if (l == r || start == end) return nq::magnitude(value(r));
        return visit([&](const auto& table) -> ull {
            if (l <= table[end - 1].first) return table[end - 1].gcd;
            if (l > table[start].first) return nq::magnitude(value(r));
            auto it = partition_point(table.begin() + start, table.begin() + end,
                [l](const auto& change) { return change.first >= l; });
            return (it - 1)->gcd;
        }, changes);
    }

    template<bool Maximum>
    ll extreme(int l, int r) const {
        auto key = [this](int i) { return value(i); };
        if constexpr (Maximum) return key(maximum.index(l, r, key));
        else return key(minimum.index(l, r, key));
    }

public:
    StaticRangeBasic() = default;
    StaticRangeBasic(const vector<ll>& a) { init(a); }

    void init(const vector<ll>& a) {
        n = nq::index_size(a.size());
        pre.resize(size_t(n) + 1);
        pre[0] = 0;
        ull largest = 0;
        ll lo = INF, hi = Node::NEG;
        for (int i = 0; i < n; ++i) {
            pre[i + 1] = pre[i] + ull(a[i]);
            largest = max(largest, nq::magnitude(a[i]));
            lo = min(lo, a[i]), hi = max(hi, a[i]);
        }
        if (lo >= INT16_MIN && hi <= INT16_MAX) {
            if (build_dense<int16_t>(a)) return;
        } else if (lo >= INT32_MIN && hi <= INT32_MAX) {
            if (build_dense<int32_t>(a)) return;
        } else if (build_dense<ll>(a)) return;

        dense = monostate{};
        auto key = [&](int i) { return a[i]; };
        maximum.init(n, key);
        minimum.init(n, key);
        if (largest <= UINT16_MAX) build_gcd<uint16_t>(a);
        else if (largest <= UINT32_MAX) build_gcd<uint32_t>(a);
        else build_gcd<ull>(a);
    }
    bool norm(int& l, int& r) const {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r;
    }
    Node query(int l, int r) const {
        if (!norm(l, r)) return {};
        ll sum = nq::from_bits(pre[r + 1] - pre[l]);
        if (l == r) return {sum, sum, sum, nq::from_bits(nq::magnitude(sum))};
        if (dense.index()) return dense_query<true, true, true>(l, r, sum);
        return {sum, extreme<true>(l, r), extreme<false>(l, r), nq::from_bits(gcd_at(l, r))};
    }
    ll range_sum(int l, int r) const {
        return norm(l, r) ? nq::from_bits(pre[r + 1] - pre[l]) : 0;
    }
    ll range_max(int l, int r) const {
        if (!norm(l, r)) return Node::NEG;
        if (l == r) return value(l);
        return dense.index() ? dense_query<true, false, false>(l, r).mx : extreme<true>(l, r);
    }
    ll range_min(int l, int r) const {
        if (!norm(l, r)) return INF;
        if (l == r) return value(l);
        return dense.index() ? dense_query<false, true, false>(l, r).mn : extreme<false>(l, r);
    }
    ll range_gcd(int l, int r) const {
        if (!norm(l, r)) return 0;
        if (l == r) return nq::from_bits(nq::magnitude(value(l)));
        return dense.index() ? dense_query<false, false, true>(l, r).g : nq::from_bits(gcd_at(l, r));
    }
};

#endif
