#include <bits/stdc++.h>
using namespace std;

/**
 * 可持久化动态开点线段树；支持区间加懒标记
 * 每次修改只复制访问到的节点，旧版本不变
 *
 * 状态定义：
 * root[i] 由外部维护，表示第 i 个版本 / 结构位置对应的线段树根节点
 * Node 维护区间 sum / mx / mn
 * add_tag[u] 表示节点 u 尚未下传给儿子的区间加懒标记
 *
 * 操作：
 * init(L, R)：             动态开点，不建树，适合值域 V 很大；初始 root = 0
 * init(a)：                按数组建整棵树，返回初始 root，时间/空间 O(n)
 * apply(root, l, r, v)：   基于 root，把区间 [l, r] 全部加上 v，并返回新 root
 * apply(root, p, v)：      基于 root，把位置 p 加上 v，并返回新 root
 * set(root, p, v)：        基于 root，把位置 p 设为 v，并返回新 root
 * query(root, l, r)：      查询 root 对应版本中区间 [l, r] 的 Node
 * get(root, p)：           查询 root 对应版本中位置 p 的 Node
 *
 * 外部 root 使用：
 * 1. 全 0 初始版本：
 *      vector<int> root(q + 1);
 *      root[0] = 0;
 *      root[i] = seg.apply(root[i - 1], l, r, v);
 * 2. 从旧版本分叉：
 *      root.push_back(seg.apply(root[old_ver], l, r, v));
 * 3. 每次基于最新版：
 *      root.push_back(seg.set(root.back(), p, v));
 *
 * 注意：值域区间是 [L, R]，由构造函数传入
 * E 是空查询单位元，Z(l, r) 为 [l, r] 的空节点
 * modify 采用懒标记永久化，不下传懒标记
 * query 使用 tag 携带祖先懒标记
 *
 * 复杂度：单次修改 / 查询 O(log V)
 * 空间：O(q log V)
 * 前置条件：L<=R；root 合法；修改点、修改区间与查询区间位于 [L,R] 内，且区间非空
 */
template<class T>
struct PersistentLazySegTree {
    static constexpr T INF = numeric_limits<T>::max() / 2;
    // -----------------------------修改开始----------------------------------
    struct Node {
        T sum, mx, mn;
        int ls, rs;
    };
    Node E = {0, -INF, INF, 0, 0};
    Node Z(T l, T r) {
        return {0, 0, 0, 0, 0};
    }
    Node merge(Node a, Node b) {
        Node res;
        res.sum = a.sum + b.sum;
        res.mx = max(a.mx, b.mx);
        res.mn = min(a.mn, b.mn);
        res.ls = res.rs = 0;
        return res;
    }
    void leaf(int u, T p, T v) {
        Node& cur = tr[u];
        cur.sum = v;
        cur.mx = cur.mn = v;
    }
    void pushup(int u) {  // 不能用 merge，否则会丢失儿子指针
        Node &cur = tr[u], &lson = tr[tr[u].ls], &rson = tr[tr[u].rs];
        cur.sum = lson.sum + rson.sum;
        cur.mx = max(lson.mx, rson.mx);
        cur.mn = min(lson.mn, rson.mn);
    }
    // 按需要修改懒标记
    vector<T> add_tag;
    void add_node(Node& cur, T l, T r, T v) {
        cur.sum += v * (r - l + 1);
        cur.mx += v;
        cur.mn += v;
    }
    void apply_add(int u, T l, T r, T v) {
        add_node(tr[u], l, r, v);
        add_tag[u] += v;
    }
    // -----------------------------修改结束----------------------------------
    // 部分修改时复制并下传已有标记。
    T L, R;
    vector<Node> tr;
    PersistentLazySegTree() {}
    PersistentLazySegTree(T _L, T _R) { init(_L, _R); }
    void init(T _L, T _R) {
        L = _L, R = _R;
        tr.clear(); tr.reserve(1 << 20); tr.push_back(Z(L, R));
        add_tag.clear(); add_tag.reserve(1 << 20); add_tag.push_back(0);
    }
    int init(const vector<T>& a) {
        int n = a.size();
        init(0, n - 1);
        return build(L, R, a);
    }
    int new_node(T l, T r) {
        int id = tr.size();
        tr.push_back(Z(l, r));
        add_tag.push_back(0);
        return id;
    }
    int new_node(Node x, T tag) {
        int id = tr.size();
        tr.push_back(x);
        add_tag.push_back(tag);
        return id;
    }
    int clone(int u, T l, T r) {
        if (!u) return new_node(l, r);
        return new_node(tr[u], add_tag[u]);
    }
    int build(T l, T r, const vector<T>& a) {
        int u = new_node(l, r);
        if (l == r) {
            leaf(u, l, a[l]);
            return u;
        }
        T mid = midpoint(l, r);
        tr[u].ls = build(l, mid, a);
        tr[u].rs = build(mid + 1, r, a);
        pushup(u);
        return u;
    }
    int modify(int u, T l, T r, T ql, T qr, T v) {
        int cur = clone(u, l, r);
        modify_node(cur, l, r, ql, qr, v);
        return cur;
    }
    int apply(int root, T l, T r, T v) {
        if (l > r || !v) return root;
        l = max(l, L), r = min(r, R);
        if (l > r) return root;
        return modify(root, L, R, l, r, v);
    }
    int apply(int root, T p, T v) { return apply(root, p, p, v); }
    int set(int root, T p, T v) {
        if (p < L || p > R) return root;
        return assign_point(root, L, R, p, v, 0);
    }
    Node query(int u, T l, T r, T ql, T qr, T tag) {
        if (!u || (ql <= l && r <= qr)) {
            l = max(l, ql), r = min(r, qr);
            Node res = u ? tr[u] : Z(l, r);
            add_parts(l, r, tag, [&](T v) { add_node(res, l, r, v); });
            return res;
        }
        T mid = midpoint(l, r);
        tag += add_tag[u];
        if (qr <= mid) return query(tr[u].ls, l, mid, ql, qr, tag);
        if (ql > mid) return query(tr[u].rs, mid + 1, r, ql, qr, tag);
        return merge(query(tr[u].ls, l, mid, ql, qr, tag),
                     query(tr[u].rs, mid + 1, r, ql, qr, tag));
    }
    Node query(int root, T l, T r) {
        if (l > r) return E;
        l = max(l, L), r = min(r, R);
        if (l > r) return E;
        return query(root, L, R, l, r, 0);
    }
    Node get(int root, T p) { return query(root, p, p); }

private:
    template<class Add>
    static void add_parts(T l, T r, T v, Add apply) {
        if (!v) return;
        if constexpr (is_integral_v<T> && is_signed_v<T>) {
            T len = r - l + 1, product;
            if (__builtin_mul_overflow(v, len, &product)) {
                // 总和可以表示时，增量乘长度仍可能超出 T。
                T step = (v > 0 ? numeric_limits<T>::max() : numeric_limits<T>::lowest()) / len;
                while (v > 0 ? v > step : v < step) {
                    apply(step);
                    v -= step;
                }
            }
        }
        apply(v);
    }
    void inherit(int u, T l, T r, T v) {
        add_parts(l, r, v, [&](T part) { apply_add(u, l, r, part); });
        if (l == r) add_tag[u] = 0;
    }
    int assign_point(int u, T l, T r, T p, T v, T carry) {
        if (l == r) {
            Node old = u ? tr[u] : Z(l, r);
            if (carry) add_node(old, l, r, carry);
            if (old.sum == v) return u;
            int cur = clone(u, l, r);
            leaf(cur, l, v);
            add_tag[cur] = 0;
            return cur;
        }
        T mid = midpoint(l, r);
        carry += add_tag[u];
        int ls = tr[u].ls, rs = tr[u].rs;
        if (p <= mid) {
            int next = assign_point(ls, l, mid, p, v, carry);
            if (next == ls) return u;
            ls = next;
            if (carry) {
                rs = clone(rs, mid + 1, r);
                inherit(rs, mid + 1, r, carry);
            }
        } else {
            int next = assign_point(rs, mid + 1, r, p, v, carry);
            if (next == rs) return u;
            rs = next;
            if (carry) {
                ls = clone(ls, l, mid);
                inherit(ls, l, mid, carry);
            }
        }
        int cur = clone(u, l, r);
        tr[cur].ls = ls, tr[cur].rs = rs;
        add_tag[cur] = 0;
        pushup(cur);
        return cur;
    }
    void modify_node(int u, T l, T r, T ql, T qr, T v) {
        if (ql <= l && r <= qr) {
            apply_add(u, l, r, v);
            if (l == r) add_tag[u] = 0;
            return;
        }
        // 只把标记下传到本次新版本的节点。
        T mid = midpoint(l, r), tag = add_tag[u];
        int ls = tr[u].ls, rs = tr[u].rs;
        if (tag || ql <= mid) {
            ls = clone(ls, l, mid);
            if (tag) inherit(ls, l, mid, tag);
            if (ql <= mid) modify_node(ls, l, mid, ql, qr, v);
        }
        if (tag || qr > mid) {
            rs = clone(rs, mid + 1, r);
            if (tag) inherit(rs, mid + 1, r, tag);
            if (qr > mid) modify_node(rs, mid + 1, r, ql, qr, v);
        }
        tr[u].ls = ls, tr[u].rs = rs;
        add_tag[u] = 0;
        pushup(u);
    }
};