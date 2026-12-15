#ifndef NQ_MAX_SUBARRAY_ASSIGN_CPP
#define NQ_MAX_SUBARRAY_ASSIGN_CPP

#include <bits/stdc++.h>
#include "max_subarray_node.hpp"
using namespace std;

/*
RangeAssignMaxSubarray：区间赋值 + 区间最大非空子段和，0-based，闭区间 [l,r]。
建树 O(n)，修改和查询 O(logn)。
*/

struct RangeAssignMaxSubarray {
    using ll = long long;
    using Node = nq::MaxSubarrayNode;
    static constexpr ll NEG = Node::NEG;

private:
    using Data = nq::MaxSubarrayData;
    struct Segment {
        Data data;
        ll tag;
    };

    int n = 0;
    vector<Segment> tr;

    static size_t right_child(size_t u, int left_len) { return u + 2 * size_t(left_len); }

    void apply_set(size_t u, int len, ll v) {
        // 只有内部结点需要标记。长度大于 1 时赋 LLONG_MIN 的区间和不可表示。
        tr[u] = {nq::constant_max_subarray_data(v, len), len > 1 ? v : NEG};
    }
    void build(size_t u, int l, int r, const vector<ll>& a) {
        if (r - l == 1) {
            apply_set(u, 1, a[l]);
            return;
        }
        int mid = l + (r - l) / 2;
        size_t left = u + 1, right = right_child(u, mid - l);
        build(left, l, mid, a);
        build(right, mid, r, a);
        tr[u] = {nq::merge_max_subarray_data(tr[left].data, tr[right].data), NEG};
    }
    void set(size_t u, int l, int r, int ql, int qr, ll v) {
        if (ql <= l && r <= qr) {
            apply_set(u, r - l, v);
            return;
        }
        int mid = l + (r - l) / 2;
        size_t left = u + 1, right = right_child(u, mid - l);
        if (ll old = tr[u].tag; old != NEG) {
            if (old == v) return;
            apply_set(left, mid - l, old);
            apply_set(right, r - mid, old);
            tr[u].tag = NEG;
        }
        if (ql < mid) set(left, l, mid, ql, qr, v);
        if (qr > mid) set(right, mid, r, ql, qr, v);
        tr[u].data = nq::merge_max_subarray_data(tr[left].data, tr[right].data);
    }
    Data query(size_t u, int l, int r, int ql, int qr) const {
        const Segment& curr = tr[u];
        if (ql <= l && r <= qr) return curr.data;
        if (curr.tag != NEG) return nq::constant_max_subarray_data(curr.tag, min(r, qr) - max(l, ql));
        int mid = l + (r - l) / 2;
        size_t right = right_child(u, mid - l);
        if (qr <= mid) return query(u + 1, l, mid, ql, qr);
        if (ql >= mid) return query(right, mid, r, ql, qr);
        return nq::merge_max_subarray_data(query(u + 1, l, mid, ql, qr), query(right, mid, r, ql, qr));
    }

public:
    RangeAssignMaxSubarray() = default;
    RangeAssignMaxSubarray(const vector<ll>& a) { init(a); }

    Node empty() const { return {}; }
    Node single(ll v) const { return nq::single_max_subarray(v); }
    Node same(ll v, int len) const { return nq::constant_max_subarray(v, len); }
    Node merge(const Node& a, const Node& b) const { return nq::merge_max_subarray(a, b); }

    void init(const vector<ll>& a) {
        n = nq::index_size(a.size());
        tr.resize(n ? size_t(n) * 2 - 1 : 0);
        if (n) build(0, 0, n, a);
    }
    void set(int l, int r, ll v) {
        l = max(l, 0), r = min(r, n - 1);
        if (l <= r) set(0, 0, n, l, r + 1, v);
    }
    Node query(int l, int r) const {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return {};
        Data a = query(0, 0, n, l, r + 1);
        return {a.sum, a.pref, a.suff, a.best, r - l + 1};
    }
    ll range_max_subarray(int l, int r) const {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r ? query(0, 0, n, l, r + 1).best : NEG;
    }
};

#endif
