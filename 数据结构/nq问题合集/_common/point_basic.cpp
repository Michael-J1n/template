#ifndef NQ_POINT_BASIC_CPP
#define NQ_POINT_BASIC_CPP

#include <bits/stdc++.h>
#include "basic_range_node.hpp"
using namespace std;

/*
PointRangeBasic：单点修改 + 区间 sum/max/min/gcd，0-based，闭区间 [l,r]。
set(p, v) 单点赋值，add(p, v) 单点加。
建树 O(n)，修改和查询 O(logn)。
*/

struct PointRangeBasic {
    using ll = long long;
    using ull = nq::ull;
    using Node = nq::BasicRangeNode;
    static constexpr ll INF = Node::INF;

private:
    using Data = nq::BasicRangeData;
    int n = 0;
    vector<Data> tr;

    bool valid_point(int p) const { return 0 <= p && p < n; }
    void put(int p, ll v) {
        size_t u = size_t(n) + p;
        tr[u] = nq::constant_basic_range(v, 1);
        for (u >>= 1; u; u >>= 1) tr[u] = nq::merge_basic_data(tr[u * 2], tr[u * 2 + 1]);
    }
    template<class T, bool StopAtOne = false, class Select, class Combine>
    T fold(int l, int r, T result, Select select, Combine combine) const {
        // 归并顺序无关，叶子可直接放在 [n, 2*n)。
        for (size_t lo = size_t(n) + l, hi = size_t(n) + r + 1; lo < hi; lo >>= 1, hi >>= 1) {
            if (lo & 1) result = combine(result, select(tr[lo++]));
            if (hi & 1) result = combine(result, select(tr[--hi]));
            if constexpr (StopAtOne) {
                if (result == 1) return result;
            }
        }
        return result;
    }
    bool norm(int& l, int& r) const {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r;
    }

public:
    PointRangeBasic() = default;
    PointRangeBasic(const vector<ll>& a) { init(a); }

    Node empty() const { return {}; }
    Node single(ll v) const { return nq::decode_basic_data(nq::constant_basic_range(v, 1)); }
    Node merge(const Node& a, const Node& b) const { return nq::merge_basic_range(a, b); }

    void init(const vector<ll>& a) {
        n = nq::index_size(a.size());
        tr.resize(size_t(n) * 2);
        for (int i = 0; i < n; ++i) tr[size_t(n) + i] = nq::constant_basic_range(a[i], 1);
        for (size_t u = n; u > 1;) {
            --u;
            tr[u] = nq::merge_basic_data(tr[u * 2], tr[u * 2 + 1]);
        }
    }
    void set(int p, ll v) {
        if (valid_point(p)) put(p, v);
    }
    void add(int p, ll v) {
        if (v && valid_point(p)) put(p, tr[size_t(n) + p].mn + v);
    }
    ll get(int p) const {
        return valid_point(p) ? tr[size_t(n) + p].mn : 0;
    }
    Node query(int l, int r) const {
        if (!norm(l, r)) return {};
        return nq::decode_basic_data(fold(l, r, Data{}, [](const Data& a) -> const Data& { return a; },
            nq::merge_basic_data<>));
    }
    ll range_sum(int l, int r) const {
        if (!norm(l, r)) return 0;
        return nq::from_bits(fold(l, r, ull(0), [](const Data& a) { return a.sum; }, plus<ull>{}));
    }
    ll range_max(int l, int r) const {
        if (!norm(l, r)) return Node::NEG;
        return fold(l, r, Node::NEG, [](const Data& a) { return a.mx; }, [](ll a, ll b) { return max(a, b); });
    }
    ll range_min(int l, int r) const {
        if (!norm(l, r)) return Node::INF;
        return fold(l, r, Node::INF, [](const Data& a) { return a.mn; }, [](ll a, ll b) { return min(a, b); });
    }
    ll range_gcd(int l, int r) const {
        if (!norm(l, r)) return 0;
        return nq::from_bits(fold<ull, true>(l, r, 0, [](const Data& a) { return a.g; }, nq::basic_gcd));
    }
};

#endif
