#ifndef NQ_RANGE_ASSIGN_BASIC_CPP
#define NQ_RANGE_ASSIGN_BASIC_CPP

#include <bits/stdc++.h>
#include "basic_range_node.hpp"
using namespace std;

/*
RangeAssignBasic：区间赋值 + 区间 sum/max/min/gcd，0-based，闭区间 [l,r]。
set(l, r, v) 区间赋值，set(p, v) 单点赋值。
建树 O(n)，修改和查询 O(logn)。
*/

struct RangeAssignBasic {
    using ll = long long;
    using Node = nq::BasicRangeNode;
    static constexpr ll INF = Node::INF;

private:
    using Data = nq::BasicRangeData;
    using ull = nq::ull;
    int n = 0;
    vector<Data> tr;

    static size_t right_child(size_t u, int left_len) { return u + 2 * size_t(left_len); }

    void build(size_t u, int l, int r, const vector<ll>& a) {
        if (r - l == 1) {
            tr[u] = nq::constant_basic_range(a[l], 1);
            return;
        }
        int mid = l + (r - l) / 2;
        size_t left = u + 1, right = right_child(u, mid - l);
        build(left, l, mid, a);
        build(right, mid, r, a);
        tr[u] = nq::merge_basic_data(tr[left], tr[right]);
    }
    void set(size_t u, int l, int r, int ql, int qr, ll v) {
        if (ql <= l && r <= qr) {
            tr[u] = nq::constant_basic_range(v, r - l);
            return;
        }
        int mid = l + (r - l) / 2;
        size_t left = u + 1, right = right_child(u, mid - l);
        if (tr[u].mn == tr[u].mx) {
            ll value = tr[u].mn;
            if (value == v) return;
            // 父区间全相等时直接还原孩子，无须额外赋值标记。
            tr[left] = nq::constant_basic_range(value, mid - l);
            tr[right] = nq::constant_basic_range(value, r - mid);
        }
        if (ql < mid) set(left, l, mid, ql, qr, v);
        if (qr > mid) set(right, mid, r, ql, qr, v);
        tr[u] = nq::merge_basic_data(tr[left], tr[right]);
    }
    template<class T, bool StopAtOne = false, class Read, class Merge>
    T fold(size_t u, int l, int r, int ql, int qr, Read read, Merge merge) const {
        const Data& curr = tr[u];
        if (ql <= l && r <= qr) return read(curr, 0);
        if (curr.mn == curr.mx) return read(curr, min(r, qr) - max(l, ql));
        int mid = l + (r - l) / 2;
        size_t right = right_child(u, mid - l);
        if (qr <= mid) return fold<T, StopAtOne>(u + 1, l, mid, ql, qr, read, merge);
        if (ql >= mid) return fold<T, StopAtOne>(right, mid, r, ql, qr, read, merge);
        T a = fold<T, StopAtOne>(u + 1, l, mid, ql, qr, read, merge);
        if constexpr (StopAtOne) {
            if (a == 1) return a;
        }
        return merge(a, fold<T, StopAtOne>(right, mid, r, ql, qr, read, merge));
    }
    bool norm(int& l, int& r) const {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r;
    }
    template<class T, bool StopAtOne = false, class Read, class Merge>
    T scalar(int l, int r, T identity, Read read, Merge merge) const {
        return norm(l, r) ? fold<T, StopAtOne>(0, 0, n, l, r + 1, read, merge) : identity;
    }

public:
    RangeAssignBasic() = default;
    RangeAssignBasic(const vector<ll>& a) { init(a); }

    Node merge(const Node& a, const Node& b) const { return nq::merge_basic_range(a, b); }

    void init(const vector<ll>& a) {
        n = nq::index_size(a.size());
        tr.resize(n ? size_t(n) * 2 - 1 : 0);
        if (n) build(0, 0, n, a);
    }
    void set(int l, int r, ll v) {
        if (norm(l, r)) set(0, 0, n, l, r + 1, v);
    }
    void set(int p, ll v) { set(p, p, v); }
    Node query(int l, int r) const {
        if (!norm(l, r)) return {};
        auto read = [](const Data& a, int len) -> Data {
            return {len ? ull(a.mn) * ull(len) : a.sum, a.mx, a.mn, a.g};
        };
        return nq::decode_basic_data(fold<Data>(0, 0, n, l, r + 1, read, nq::merge_basic_data<>));
    }
    ll get(int p) const { return range_sum(p, p); }
    ll range_sum(int l, int r) const {
        return nq::from_bits(scalar(l, r, ull(0), [](const Data& a, int len) {
            return len ? ull(a.mn) * ull(len) : a.sum;
        }, plus<ull>{}));
    }
    ll range_max(int l, int r) const {
        return scalar(l, r, Node::NEG, [](const Data& a, int) { return a.mx; }, [](ll a, ll b) { return max(a, b); });
    }
    ll range_min(int l, int r) const {
        return scalar(l, r, Node::INF, [](const Data& a, int) { return a.mn; }, [](ll a, ll b) { return min(a, b); });
    }
    ll range_gcd(int l, int r) const {
        return nq::from_bits(scalar<ull, true>(l, r, 0, [](const Data& a, int) { return a.g; }, nq::basic_gcd));
    }
};

#endif
