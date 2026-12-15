#ifndef NQ_MAX_SUBARRAY_POINT_CPP
#define NQ_MAX_SUBARRAY_POINT_CPP

#include <bits/stdc++.h>
#include "max_subarray_node.hpp"
using namespace std;

/*
MaxSubarraySegTree：单点修改 + 区间最大非空子段和，0-based，闭区间 [l,r]。
set(p, v) 单点赋值，add(p, v) 单点加。
建树 O(n)，修改和查询 O(logn)。
*/

struct MaxSubarraySegTree {
    using ll = long long;
    using Node = nq::MaxSubarrayNode;
    static constexpr ll NEG = Node::NEG;

private:
    using Data = nq::MaxSubarrayData;
    int n = 0;
    vector<Data> tr;

    bool valid_point(int p) const { return 0 <= p && p < n; }
    void put(int p, ll v) {
        Data* level = tr.data();
        level[p] = {v, v, v, v};
        for (int len = n; (p >>= 1) < (len >> 1); len >>= 1) {
            Data* parents = level + len;
            parents[p] = nq::merge_max_subarray_data(level[p * 2], level[p * 2 + 1]);
            level = parents;
        }
    }
    template<class Left, class Right>
    void visit(int l, int r, Left take_left, Right take_right) const {
        const Data* level = tr.data();
        for (int lo = l, hi = r + 1, len = n; lo < hi; lo >>= 1, hi >>= 1, len >>= 1) {
            if (lo & 1) take_left(level[lo++]);
            if (hi & 1) take_right(level[--hi]);
            level += len;
        }
    }

public:
    MaxSubarraySegTree() = default;
    MaxSubarraySegTree(const vector<ll>& a) { init(a); }

    Node empty() const { return {}; }
    Node single(ll v) const { return nq::single_max_subarray(v); }
    Node merge(const Node& a, const Node& b) const { return nq::merge_max_subarray(a, b); }

    void init(const vector<ll>& a) {
        n = nq::index_size(a.size());
        // 从叶到根逐层紧凑存储，长度 2^k 的一层有 floor(n/2^k) 个完整区间。
        tr.resize(size_t(n) * 2 - __builtin_popcount(unsigned(n)));
        for (int i = 0; i < n; ++i) tr[i] = {a[i], a[i], a[i], a[i]};
        Data* level = tr.data();
        for (int len = n; len > 1; len >>= 1) {
            Data* parents = level + len;
            for (int p = 0; p < len / 2; ++p) {
                parents[p] = nq::merge_max_subarray_data(level[p * 2], level[p * 2 + 1]);
            }
            level = parents;
        }
    }
    void set(int p, ll v) {
        if (valid_point(p)) put(p, v);
    }
    void add(int p, ll v) {
        if (v && valid_point(p)) put(p, tr[p].sum + v);
    }
    ll get(int p) const { return valid_point(p) ? tr[p].sum : 0; }

    Node query(int l, int r) const {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return {};
        Data left{}, right{};
        bool has_left = false, has_right = false;
        visit(l, r, [&](const Data& a) {
            left = has_left ? nq::merge_max_subarray_data(left, a) : a;
            has_left = true;
        }, [&](const Data& a) {
            right = has_right ? nq::merge_max_subarray_data(a, right) : a;
            has_right = true;
        });
        if (has_left && has_right) left = nq::merge_max_subarray_data(left, right);
        const Data& out = has_left ? left : right;
        return {out.sum, out.pref, out.suff, out.best, r - l + 1};
    }
    ll range_max_subarray(int l, int r) const {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return NEG;
        ll best = NEG, suff = 0, pref = 0;
        bool has_left = false, has_right = false;
        visit(l, r, [&](const Data& a) {
            best = max(best, a.best);
            if (has_left) {
                best = max(best, suff + a.pref);
                suff = max(a.suff, suff + a.sum);
            } else {
                suff = a.suff;
                has_left = true;
            }
        }, [&](const Data& a) {
            best = max(best, a.best);
            if (has_right) {
                best = max(best, a.suff + pref);
                pref = max(a.pref, a.sum + pref);
            } else {
                pref = a.pref;
                has_right = true;
            }
        });
        return has_left && has_right ? max(best, suff + pref) : best;
    }
};

#endif
