#include <bits/stdc++.h>
using namespace std;

struct tr_node {
    long long l, r;
    mutable long long v;
    tr_node(long long l, long long r, long long v) : l(l), r(r), v(v) {}
    bool operator<(const tr_node& o) const { return l < o.l; }
};
struct ODT {
    long long n = 1;
    set<tr_node> tree;
    ODT(set<tr_node> st) : tree(move(st)) { n = tree.rbegin()->r + 1; }
    ODT(const vector<long long>& a) : n(a.size() - 1) {
        for (long long l = 0; l <= n; ) {
            long long r = l;
            while (r + 1 <= n && a[r + 1] == a[l]) ++r;
            tree.emplace_hint(tree.end(), l, r, a[l]);
            l = r + 1;
        }
        ++n;
    }
    auto split(long long pos) {
        if (pos >= n) return tree.end();
        auto it = tree.lower_bound(tr_node(pos, 0, 0));
        if (it != tree.end() && it->l == pos) return it;
        auto left = tree.extract(prev(it));
        long long r = left.value().r, v = left.value().v;
        left.value().r = pos - 1;
        tree.insert(it, move(left));
        return tree.emplace_hint(it, pos, r, v);
    }
    void split(int l, int r) {
        split(l);
        if (r + 1 < n) split(r + 1);
    }
    void assign(long long l, long long r, long long v) {
        auto end = split(r + 1), begin = split(l), after = next(begin);
        auto node = tree.extract(begin);
        tree.erase(after, end);
        node.value().r = r, node.value().v = v;
        // merge_around(tree.insert(end, move(node)));  // merge_around 可选，不影响均摊复杂度
        tree.insert(end, move(node));
    }
    template<class F>
    void for_each(long long l, long long r, F&& f) const {
        auto it = prev(tree.upper_bound(tr_node(l, 0, 0)));
        for (; it != tree.end() && it->l <= r; ++it) {
            f(max(l, it->l), min(r, it->r), it->v);
        }
    }
};
template<class T>
struct Fenwick {
    int n;
    vector<T> tr;
    Fenwick(int n) : n(n), tr(n + 1, 0) {}
    Fenwick(const vector<T>& a) : n(a.size()), tr(n + 1, 0) {
        for (int i = 1; i <= n; ++i) {
            int j = i & (i - 1);
            tr[i] = j ? T(Bits(a[i - 1]) - a[j - 1]) : a[i - 1];
        }
    }
    void add(int x, T v) {
        for (++x; x <= n; x += x & -x) tr[x] = T(Bits(tr[x]) + v);
    }
    void update(int l, int r, T v) { add(l, v), add(r + 1, T(Bits(0) - v)); }
    T query(int x) {
        Bits res = 0;
        for (++x; x > 0; x -= x & -x) res += tr[x];
        return T(res);
    }
private:
    using Bits = conditional_t<is_integral_v<T>, unsigned long long, T>;
};

void answer(const vector<long long>& a, vector<vector<int>>& queries) {
    ODT tr(a);                  // ODT 只维护连续颜色段边界
    Fenwick<long long> bit(a);  // 树状数组维护真实值
    for (auto& q : queries) {
        int op = q[0], l = q[1], r = q[2]; long long x = q[3];
        if (op == 1) {          // 区间 [l,r] 加 x；维护连续段边界并更新树状数组上的真实值
            tr.split(l, r);
            bit.update(l, r, x);
        } else {                // 遍历在 [l,r] 中的连续颜色段，并用 x 推平
            // 维护推平后的真实值和连续段边界
            tr.for_each(l, r, [&](long long L, long long R, long long) {
                long long v = bit.query(L);
                // 当前连续段 [L, R] 的值为 v，做统计
                cout << L << " " << R << " " << v << '\n';
                bit.update(L, R, (long long)((unsigned long long)x - v));
            });
            tr.assign(l, r, 0);  // 这里只需要维护段边界。
        }
    }
}