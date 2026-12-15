#include <bits/stdc++.h>
using namespace std;

/**
 * 吉司机线段树 / Segment Tree Beats
 *
 * 状态定义：
 * sum：区间和
 * mx, se, cmx：最大值、严格次大值、最大值个数
 * mn, se2, cmn：最小值、严格次小值、最小值个数
 * add：区间加懒标记
 *
 * 支持操作：
 * range_chmin(l, r, x)：a[i] = min(a[i], x)
 * range_chmax(l, r, x)：a[i] = max(a[i], x)
 * range_add(l, r, x)：a[i] += x
 *
 * 复杂度：
 * 建树和空间 O(n)，区间加和查询 O(log(n+1))，单次 chmin/chmax 最坏 O(n)。
 * Q 次混合操作总时间 O(n log(n+1) + Q log²(n+1))。
 * 不含区间加时总时间 O((n+Q) log(n+1))。
 * 前置条件：构造数组非空；修改与查询区间均位于 [0,n-1] 且非空
 */
template<class T>
struct SegBeats {
    static constexpr T INF = numeric_limits<T>::max();
    static constexpr T NINF = numeric_limits<T>::lowest();
    struct Node {
        T sum, mx, se, mn, se2, add;
        int cmx, cmn;
    };
    int n;
    vector<Node> tr;
    SegBeats() {}
    SegBeats(const vector<T>& a) : n(a.size()) {
        tr.resize(n * 4 + 5);
        build(1, 0, n - 1, a);
    }
    Node merge(const Node& a, const Node& b) {
        Node c;
        c.sum = a.sum + b.sum;
        if (a.mx == b.mx) {
            c.mx = a.mx;
            c.cmx = a.cmx + b.cmx;
            c.se = max(a.se, b.se);
        } else if (a.mx > b.mx) {
            c.mx = a.mx;
            c.cmx = a.cmx;
            c.se = max(a.se, b.mx);
        } else {
            c.mx = b.mx;
            c.cmx = b.cmx;
            c.se = max(a.mx, b.se);
        }
        if (a.mn == b.mn) {
            c.mn = a.mn;
            c.cmn = a.cmn + b.cmn;
            c.se2 = min(a.se2, b.se2);
        } else if (a.mn < b.mn) {
            c.mn = a.mn;
            c.cmn = a.cmn;
            c.se2 = min(a.se2, b.mn);
        } else {
            c.mn = b.mn;
            c.cmn = b.cmn;
            c.se2 = min(a.mn, b.se2);
        }
        c.add = 0;
        return c;
    }
    void pushup(int u) {
        tr[u] = merge(tr[u << 1], tr[u << 1 | 1]);
    }
    void build(int u, int l, int r, const vector<T>& a) {
        if (l == r) {
            T x = a[l];
            tr[u] = {x, x, NINF, x, INF, 0, 1, 1};
            return;
        }
        int mid = (l + r) >> 1;
        build(u << 1, l, mid, a);
        build(u << 1 | 1, mid + 1, r, a);
        pushup(u);
    }
    static auto arith(T x) {
        if constexpr (is_integral_v<T>) return make_unsigned_t<common_type_t<T, int>>(x);
        else return x;
    }
    void apply_add(int u, int l, int r, T x) {
        Node& a = tr[u];
        a.sum = static_cast<T>(arith(a.sum) + arith(r - l + 1) * arith(x));
        auto shift = [x](T v) { return static_cast<T>(arith(v) + arith(x)); };
        if (a.mn != a.mx) {
            a.se = shift(a.se);
            a.se2 = shift(a.se2);
            a.add = shift(a.add);
        }
        a.mx = shift(a.mx);
        a.mn = shift(a.mn);
    }
    void apply_chmin(int u, T x) {
        if (tr[u].mx <= x) return;
        tr[u].sum = static_cast<T>(arith(tr[u].sum) + (arith(x) - arith(tr[u].mx)) * tr[u].cmx);
        if (tr[u].mn == tr[u].mx) tr[u].mn = x;
        else if (tr[u].se2 == tr[u].mx) tr[u].se2 = x;
        tr[u].mx = x;
    }
    void apply_chmax(int u, T x) {
        if (tr[u].mn >= x) return;
        tr[u].sum = static_cast<T>(arith(tr[u].sum) + (arith(x) - arith(tr[u].mn)) * tr[u].cmn);
        if (tr[u].mx == tr[u].mn) tr[u].mx = x;
        else if (tr[u].se == tr[u].mn) tr[u].se = x;
        tr[u].mn = x;
    }
    void pushdown(int u, int l, int r) {
        int mid = (l + r) >> 1;
        int ls = u << 1, rs = ls | 1;
        Node& a = tr[u];
        if (a.mn == a.mx) {
            int left_len = mid - l + 1, right_len = r - mid;
            if (tr[ls].mn != a.mn || tr[ls].mx != a.mx)
                tr[ls] = {static_cast<T>(arith(a.mn) * arith(left_len)), a.mx, NINF, a.mn, INF, 0, left_len, left_len};
            if (tr[rs].mn != a.mn || tr[rs].mx != a.mx)
                tr[rs] = {static_cast<T>(arith(a.mn) * arith(right_len)), a.mx, NINF, a.mn, INF, 0, right_len, right_len};
            return;
        }
        // 父区间不均匀时，将上下界还原到子节点的旧值域，先裁剪再平移。
        T mx = static_cast<T>(arith(a.mx) - arith(a.add));
        T mn = static_cast<T>(arith(a.mn) - arith(a.add));
        apply_chmin(ls, mx);
        apply_chmin(rs, mx);
        apply_chmax(ls, mn);
        apply_chmax(rs, mn);
        if (a.add) {
            apply_add(ls, l, mid, a.add);
            apply_add(rs, mid + 1, r, a.add);
            a.add = 0;
        }
    }
    void range_add(int l, int r, T x) {
        range_add(1, 0, n - 1, l, r, x);
    }
    void range_add(int u, int l, int r, int ql, int qr, T x) {
        if (qr < l || r < ql) return;
        if (ql <= l && r <= qr) {
            apply_add(u, l, r, x);
            return;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        range_add(u << 1, l, mid, ql, qr, x);
        range_add(u << 1 | 1, mid + 1, r, ql, qr, x);
        pushup(u);
    }
    void range_chmin(int l, int r, T x) {
        range_chmin(1, 0, n - 1, l, r, x);
    }
    void range_chmin(int u, int l, int r, int ql, int qr, T x) {
        if (qr < l || r < ql || tr[u].mx <= x) return;
        if (ql <= l && r <= qr && (tr[u].se < x || tr[u].mn == tr[u].mx)) {
            apply_chmin(u, x);
            return;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        range_chmin(u << 1, l, mid, ql, qr, x);
        range_chmin(u << 1 | 1, mid + 1, r, ql, qr, x);
        pushup(u);
    }
    void range_chmax(int l, int r, T x) {
        range_chmax(1, 0, n - 1, l, r, x);
    }
    void range_chmax(int u, int l, int r, int ql, int qr, T x) {
        if (qr < l || r < ql || tr[u].mn >= x) return;
        if (ql <= l && r <= qr && (tr[u].se2 > x || tr[u].mn == tr[u].mx)) {
            apply_chmax(u, x);
            return;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        range_chmax(u << 1, l, mid, ql, qr, x);
        range_chmax(u << 1 | 1, mid + 1, r, ql, qr, x);
        pushup(u);
    }
    T query_sum(int l, int r) {
        return query_sum(1, 0, n - 1, l, r);
    }
    T query_sum(int u, int l, int r, int ql, int qr) {
        if (qr < l || r < ql) return 0;
        if (ql <= l && r <= qr) return tr[u].sum;
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        return query_sum(u << 1, l, mid, ql, qr) + query_sum(u << 1 | 1, mid + 1, r, ql, qr);
    }
    T query_mx(int l, int r) {
        return query_mx(1, 0, n - 1, l, r);
    }
    T query_mx(int u, int l, int r, int ql, int qr) {
        if (qr < l || r < ql) return NINF;
        if (ql <= l && r <= qr) return tr[u].mx;
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        return max(query_mx(u << 1, l, mid, ql, qr), query_mx(u << 1 | 1, mid + 1, r, ql, qr));
    }
    T query_mn(int l, int r) {
        return query_mn(1, 0, n - 1, l, r);
    }
    T query_mn(int u, int l, int r, int ql, int qr) {
        if (qr < l || r < ql) return INF;
        if (ql <= l && r <= qr) return tr[u].mn;
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        return min(query_mn(u << 1, l, mid, ql, qr), query_mn(u << 1 | 1, mid + 1, r, ql, qr));
    }
};
