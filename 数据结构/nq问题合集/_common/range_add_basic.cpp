#ifndef NQ_RANGE_ADD_BASIC_CPP
#define NQ_RANGE_ADD_BASIC_CPP

#include <bits/stdc++.h>
#include "basic_range_node.hpp"
using namespace std;

/*
RangeAddBasic：区间加 + 区间 sum/max/min/gcd，0-based，闭区间 [l,r]。
用一棵懒线段树维护区间和、极值及相对区间最小值的差值 gcd。
建树 O(n)，修改和查询 O(logn)。
*/

struct RangeAddBasic {
    using ll = long long;
    using ull = nq::ull;
    using Node = nq::BasicRangeNode;
    static constexpr ll INF = Node::INF;

private:
    struct Data {
        ull sum = 0;
        ll mx = Node::NEG, mn = Node::INF;
        ull diff_gcd = 0;
    };
    struct Segment {
        Data data;
        ull lazy = 0;
    };

    int n = 0;
    vector<Segment> tr;

    static size_t right_child(size_t u, int left_len) { return u + 2 * size_t(left_len); }

    static Data join(const Data& a, const Data& b) {
        // 两个子区间的基准可能不同。再加上两基准之差即可合并。
        ull g = nq::basic_gcd(a.diff_gcd, b.diff_gcd);
        if (g != 1) g = nq::basic_gcd(g, ull(max(a.mn, b.mn)) - ull(min(a.mn, b.mn)));
        return {a.sum + b.sum, max(a.mx, b.mx), min(a.mn, b.mn), g};
    }
    static void shift(Data& a, int len, ull delta) {
        // 懒标记与 delta*len 可以超过 ll。用模 2^64 位型合并，端点再转回 ll。
        a.sum += delta * ull(len);
        a.mx = nq::from_bits(ull(a.mx) + delta);
        a.mn = nq::from_bits(ull(a.mn) + delta);
    }
    void apply(size_t u, int len, ull delta) {
        shift(tr[u].data, len, delta);
        tr[u].lazy += delta;
    }
    void build(size_t u, int l, int r, const vector<ll>& a) {
        if (r - l == 1) {
            tr[u].data = {ull(a[l]), a[l], a[l], 0};
            return;
        }
        int mid = l + (r - l) / 2;
        size_t left = u + 1, right = right_child(u, mid - l);
        build(left, l, mid, a);
        build(right, mid, r, a);
        tr[u].data = join(tr[left].data, tr[right].data);
    }
    void add(size_t u, int l, int r, int ql, int qr, ull delta) {
        if (ql <= l && r <= qr) {
            apply(u, r - l, delta);
            return;
        }
        int mid = l + (r - l) / 2;
        size_t left = u + 1, right = right_child(u, mid - l);
        if (ull pending = tr[u].lazy) {
            apply(left, mid - l, pending);
            apply(right, r - mid, pending);
            tr[u].lazy = 0;
        }
        if (ql < mid) add(left, l, mid, ql, qr, delta);
        if (qr > mid) add(right, mid, r, ql, qr, delta);
        tr[u].data = join(tr[left].data, tr[right].data);
    }
    template<class T, bool StopAtOne = false, class Read, class Merge>
    T fold(size_t u, int l, int r, int ql, int qr, ull inherited, Read read, Merge merge) const {
        const Segment& curr = tr[u];
        if (ql <= l && r <= qr) return read(curr.data, r - l, inherited);
        inherited += curr.lazy;
        int mid = l + (r - l) / 2;
        size_t right = right_child(u, mid - l);
        if (qr <= mid) return fold<T, StopAtOne>(u + 1, l, mid, ql, qr, inherited, read, merge);
        if (ql >= mid) return fold<T, StopAtOne>(right, mid, r, ql, qr, inherited, read, merge);
        T a = fold<T, StopAtOne>(u + 1, l, mid, ql, qr, inherited, read, merge);
        if constexpr (StopAtOne) {
            if (a == 1) return a;
        }
        return merge(a, fold<T, StopAtOne>(right, mid, r, ql, qr, inherited, read, merge));
    }
    bool norm(int& l, int& r) const {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r;
    }
    template<class T, bool StopAtOne = false, class Read, class Merge>
    T scalar(int l, int r, T identity, Read read, Merge merge) const {
        return norm(l, r) ? fold<T, StopAtOne>(0, 0, n, l, r + 1, 0, read, merge) : identity;
    }
    static ull value_gcd(const Data& a, ull inherited = 0) {
        if (a.diff_gcd == 1) return 1;
        ll mn = nq::from_bits(ull(a.mn) + inherited);
        return nq::basic_gcd(nq::magnitude(mn), a.diff_gcd);
    }

public:
    RangeAddBasic() = default;
    RangeAddBasic(const vector<ll>& a) { init(a); }

    void init(const vector<ll>& a) {
        n = nq::index_size(a.size());
        // 先序紧凑存储。长度为 m 的子树占用 2*m-1 个结点。
        tr.assign(n ? size_t(n) * 2 - 1 : 0, Segment{});
        if (n) build(0, 0, n, a);
    }
    void add(int l, int r, ll v) {
        if (v && norm(l, r)) add(0, 0, n, l, r + 1, ull(v));
    }
    Node query(int l, int r) const {
        if (!norm(l, r)) return {};
        auto read = [](Data a, int len, ull inherited) {
            if (inherited) shift(a, len, inherited);
            return a;
        };
        Data a = fold<Data>(0, 0, n, l, r + 1, 0, read, join);
        return {nq::from_bits(a.sum), a.mx, a.mn, nq::from_bits(value_gcd(a))};
    }
    ll get(int p) const { return range_sum(p, p); }
    ll range_sum(int l, int r) const {
        return nq::from_bits(scalar(l, r, ull(0), [](const Data& a, int len, ull shift) {
            return a.sum + shift * ull(len);
        }, plus<ull>{}));
    }
    ll range_max(int l, int r) const {
        return scalar(l, r, Node::NEG, [](const Data& a, int, ull shift) {
            return nq::from_bits(ull(a.mx) + shift);
        }, [](ll a, ll b) { return max(a, b); });
    }
    ll range_min(int l, int r) const {
        return scalar(l, r, Node::INF, [](const Data& a, int, ull shift) {
            return nq::from_bits(ull(a.mn) + shift);
        }, [](ll a, ll b) { return min(a, b); });
    }
    ll range_gcd(int l, int r) const {
        auto read = [](const Data& a, int, ull inherited) { return value_gcd(a, inherited); };
        return nq::from_bits(scalar<ull, true>(l, r, 0, read, nq::basic_gcd));
    }
};

#endif
