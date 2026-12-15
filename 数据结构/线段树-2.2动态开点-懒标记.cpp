#include <bits/stdc++.h>
using namespace std;

/**
 * 动态开点线段树（带懒标记）
 *
 * 功能：
 * DynamicSegTree(L, R)：初始化值域 [L, R] 的动态线段树
 * apply(l, r, v)：对区间 [l, r] 施加懒标记 v
 * apply(p, v)：对位置 p 施加懒标记 v
 * set(p, v)：将位置 p 赋值为 v
 * query(l, r)：查询区间 [l, r] 的 Node
 * get(p)：查询位置 p 的 Node
 *
 * 注意：
 * E：空区间的单位元
 * Z(l, r)：未开点区间的初始信息
 * tag_e：懒标记的单位元
 * 模板以区间加，区间求和为例
 * 
 * 复杂度：单次操作 O(logV)，空间 O(QlogV)
 */
template<class T>
struct DynamicSegTree {
    // -----------------------------修改开始----------------------------------
    struct Node {
        T len, sum;
        int ls, rs;
    };
    Node E = {0, 0, 0, 0};
    Node Z(T l, T r) {  // 节点 [l, r] 的单位元
        return {r - l + 1, 0, 0, 0};
    }
    Node merge(const Node& a, const Node& b) {
        Node res;
        res.len = a.len + b.len;
        res.sum = a.sum + b.sum;
        res.ls = res.rs = 0;
        return res;
    }
    void leaf(int u, T p, T v) {  // 将位置 p 对应的叶子节点 u 赋值为 v
        tr[u].sum = v;
    }
    vector<T> tag;
    T tag_e = 0;
    void apply(int u, T l, T r, T v) {  // 更新节点懒标记
        tr[u].sum += v * tr[u].len;
        tag[u] += v;
    }
    // -----------------------------修改结束----------------------------------
    T L, R;
    int rt;
    vector<Node> tr;
    DynamicSegTree() {}
    DynamicSegTree(T _L, T _R) { init(_L, _R); }
    void init(T _L, T _R) {
        L = _L, R = _R;
        size_t capacity = 1 << 20;
        if constexpr (is_integral_v<T>) {
            using U = make_unsigned_t<common_type_t<T, int>>;
            U span = U(R) - U(L);
            if (span < capacity / 2) capacity = 2 * (size_t(span) + 1);
        }
        tr.clear(); tr.reserve(capacity); tr.push_back(E);
        tag.clear(); tag.reserve(capacity); tag.push_back(tag_e);
        rt = new_node(L, R);
    }
    int new_node(T l, T r) {
        int id = tr.size();
        tr.push_back(Z(l, r));
        tag.push_back(tag_e);
        return id;
    }
    void pushup(int u, T l, T r) {
        T mid = midpoint(l, r);
        int ls = tr[u].ls, rs = tr[u].rs;
        Node a = ls ? tr[ls] : Z(l, mid);
        Node b = rs ? tr[rs] : Z(mid + 1, r);
        Node res = merge(a, b);
        res.ls = ls, res.rs = rs;
        tr[u] = res;
    }
    void pushdown(int u, T l, T r) {
        if (tag[u] == tag_e) return;
        T mid = midpoint(l, r);
        if (!tr[u].ls) tr[u].ls = new_node(l, mid);
        if (!tr[u].rs) tr[u].rs = new_node(mid + 1, r);
        apply(tr[u].ls, l, mid, tag[u]);
        apply(tr[u].rs, mid + 1, r, tag[u]);
        tag[u] = tag_e;
    }
    void modify(int u, T l, T r, T ql, T qr, T v) {
        if (ql <= l && r <= qr) return apply(u, l, r, v);
        pushdown(u, l, r);
        T mid = midpoint(l, r);
        if (ql <= mid) {
            if (!tr[u].ls) tr[u].ls = new_node(l, mid);
            modify(tr[u].ls, l, mid, ql, qr, v);
        }
        if (qr > mid) {
            if (!tr[u].rs) tr[u].rs = new_node(mid + 1, r);
            modify(tr[u].rs, mid + 1, r, ql, qr, v);
        }
        pushup(u, l, r);
    }
    void apply(T l, T r, T v) {
        if (l > r) return;
        l = max(l, L), r = min(r, R);
        if (l > r) return;
        modify(rt, L, R, l, r, v);
    }
    void apply(T p, T v) { apply(p, p, v); }
    void set_point(int u, T l, T r, T p, T v) {
        if (l == r) {
            leaf(u, l, v);
            tag[u] = tag_e;
            return;
        }
        pushdown(u, l, r);
        T mid = midpoint(l, r);
        if (p <= mid) {
            if (!tr[u].ls) tr[u].ls = new_node(l, mid);
            set_point(tr[u].ls, l, mid, p, v);
        } else {
            if (!tr[u].rs) tr[u].rs = new_node(mid + 1, r);
            set_point(tr[u].rs, mid + 1, r, p, v);
        }
        pushup(u, l, r);
    }
    void set(T p, T v) {
        if (p < L || p > R) return;
        set_point(rt, L, R, p, v);
    }
    Node query(int u, T l, T r, T ql, T qr) {
        if (!u) return Z(max(l, ql), min(r, qr));
        if (ql <= l && r <= qr) return tr[u];
        T mid = midpoint(l, r);
        Node res;
        if (qr <= mid) res = query(tr[u].ls, l, mid, ql, qr);
        else if (ql > mid) res = query(tr[u].rs, mid + 1, r, ql, qr);
        else res = merge(query(tr[u].ls, l, mid, ql, qr), query(tr[u].rs, mid + 1, r, ql, qr));
        if (tag[u] != tag_e) {
            // 用 0 号槽调用 apply，查询结束后还原。
            Node saved = tr[0];
            T saved_tag = tag[0];
            tr[0] = res;
            tag[0] = tag_e;
            apply(0, max(l, ql), min(r, qr), tag[u]);
            res = tr[0];
            tr[0] = saved;
            tag[0] = saved_tag;
        }
        return res;
    }
    Node query(T l, T r) {
        if (l > r) return E;
        l = max(l, L), r = min(r, R);
        if (l > r) return E;
        return query(rt, L, R, l, r);
    }
    Node get(T p) { return query(p, p); }
};