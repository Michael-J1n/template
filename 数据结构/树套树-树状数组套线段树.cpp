#include <bits/stdc++.h>
using namespace std;

/**
 * 树状数组套权值线段树 / BIT of Segment Trees【单点修改、区间顺序统计、加权求和】
 * 维护数组 a 及位置权重 w，支持单点修改和区间值域查询；数组下标 0-based，查询区间为闭区间 [l, r]，第 k 小的 k 从 1 开始。
 * 关键在于可以求出**涉及区间的加权求和**。
 * 
 * 功能：
 * BITSegTree<T> st(a, vs, w)：初始化，a 为原数组，vs 为后续操作带来的值，w 为数组对应位置的权值
 * set(p, x)：令 a[p] = x，保留 w[p]
 * set_weight(p, v)：令 w[p] = v
 * set(p, x, v)：同时修改 a[p] 和 w[p]
 * lt_cnt(l, r, x)：返回 [l, r] 中严格 <x 的元素个数
 * le_cnt(l, r, x)：返回 [l, r] 中 <=x 的元素个数
 * cnt_range(l, r, x, y)：返回 [l, r] 中值属于 [x, y] 的元素个数
 * rank(l, r, x)：返回 x 在 [l, r] 中的排名，1-based
 * pre_val(l, r, x)：返回 [l, r] 中最大 <x 的值
 * lower_bound(l, r, x)：返回 [l, r] 中最小 >=x 的值
 * upper_bound(l, r, x)：返回 [l, r] 中最小 >x 的值
 * nxt_val(l, r, x)：等价于 upper_bound
 * kth(l, r, k)：返回 [l, r] 中第 k 小，1-based
 * sum_lt / sum_le / sum_range：按值域筛选，求 a[i] 之和
 *【特殊操作：】
 * weight_lt / weight_le / weight_range：按 a[i] 筛选，求 w[i] 之和
 * sum_k_smallest(l, r, k)：返回 [l, r] 中最小 k 个元素值之和
 *
 * 适用：带单点修改的区间顺序统计、值域计数、元素和及独立权重和。所有未来 set 出现的值必须提前加入 candidates 离散化，默认 w[i] = 1。
 *
 * 复杂度：
 * 离散化 O((n+c) log(n+c))；建树 O(n log(n+1) + S)，S 为所有桶去重后的值个数之和。
 * set / 查询最坏 O(log n log m)
 * 空间最坏 O(n log(n+1) + m)，各桶只存叶子和分叉点，动态节点支持回收。
 * m 为离散化后不同值个数，c 为候选值数量。
 *
 * 前置条件：数组非空；修改下标与查询区间合法且区间非空；
 * kth 的 k 位于 [1, r-l+1]，sum_k_smallest 的 k 位于 [0, r-l+1]；
 * T 为 int 或 long long，实际查询结果须在 long long 范围内，中间和按 64 位余数计算。
 */
template<class T>
struct BITSegTree {
    static constexpr T INF = sizeof(T) == 4 ? INT_MAX : LLONG_MAX;
    static constexpr T NINF = sizeof(T) == 4 ? INT_MIN : LLONG_MIN;
    struct Node {
        int ls, rs, cnt;
        unsigned code;
        long long sum, wsum;
        Node() = default;
        Node(int ls, int rs = 0, int cnt = 0, long long sum = 0, long long wsum = 0)
            : ls(ls), rs(rs), cnt(cnt), code(0), sum(sum), wsum(wsum) {}
        Node(int ls, int rs, int cnt, unsigned code, long long sum, long long wsum)
            : ls(ls), rs(rs), cnt(cnt), code(code), sum(sum), wsum(wsum) {}
    };
    struct Stat {
        int cnt = 0;
        long long sum = 0, wsum = 0;
    };
    int n, m;
    vector<T> vals;
    vector<int> a, root, free_nodes;
    vector<long long> w;
    vector<Node> tr;
    BITSegTree() {}
    BITSegTree(int _n) { build(vector<T>(_n, T()), {}); }
    BITSegTree(int _n, const vector<T>& candidates) { build(vector<T>(_n, T()), candidates); }
    BITSegTree(const vector<T>& _a) { build(_a, {}); }
    BITSegTree(const vector<T>& _a, const vector<T>& candidates) { build(_a, candidates); }
    BITSegTree(const vector<T>& _a, const vector<T>& candidates, const vector<long long>& weights) { build(_a, candidates, weights); }
    int new_node() {
        if (!free_nodes.empty()) {
            int u = free_nodes.back();
            free_nodes.pop_back();
            tr[u] = {};
            return u;
        }
        int u = tr.size();
        if (tr.size() == tr.capacity() && tr.size() < max_nodes)
            tr.reserve(min(max_nodes, tr.size() * 2));
        tr.push_back({});
        return u;
    }
    // 保留原辅助入口的 [l, r] 参数，压缩节点从 code 取得自己的值域。
    int add(int u, int l, int r, int p, int delta, long long weight) {
        unsigned code = 2U * p + 1;
        if (!u || !tr[u].code) {
            if (!delta) {
                if (u) free_nodes.push_back(u);
                return 0;
            }
            if (!u) u = new_node();
            long long sum = delta > 0 ? vals[p] : static_cast<long long>(0ULL - vals[p]);
            long long wsum = delta > 0 ? weight : static_cast<long long>(0ULL - weight);
            tr[u] = {0, 0, delta, code, sum, wsum};
            return u;
        }
        if (delta > 0) return edit<true>(u, code, vals[p], weight, delta);
        return edit<false>(u, code, 0ULL - vals[p], 0ULL - weight, delta);
    }
    void build(const vector<T>& src, const vector<T>& candidates, const vector<long long>& weights = {}) {
        n = src.size();
        vals = src;
        vals.insert(vals.end(), candidates.begin(), candidates.end());
        sort(vals.begin(), vals.end());
        vals.erase(unique(vals.begin(), vals.end()), vals.end());
        m = vals.size();
        if (vals.capacity() / 2 > vals.size()) vals.shrink_to_fit();
        a.resize(n);
        w = weights.empty() ? vector<long long>(n, 1) : weights;
        root.assign(n + 1, 0);
        max_nodes = 1;
        for (size_t len = 1; len <= size_t(n); len *= 2)
            max_nodes += (size_t(n) / len - size_t(n) / (2 * len)) * (2 * min(len, size_t(m)) - 1);
        tr.assign(1, {});
        if (tr.capacity() > max_nodes) tr.shrink_to_fit();
        tr.reserve(n + 1);  // 每个非空 Fenwick 桶至少一片叶子。
        free_nodes.clear();
        for (int p = 0; p < n; ++p)
            a[p] = std::lower_bound(vals.begin(), vals.end(), src[p]) - vals.begin();
        vector<int> order(n), scratch(n);
        iota(order.begin(), order.end(), 0);
        for (size_t len = 1; len <= size_t(n); len *= 2) {
            if (len > 1) {
                for (size_t lo = 0; lo + len <= size_t(n); lo += len) {
                    auto first = order.begin() + lo, mid = first + len / 2, last = first + len;
                    std::merge(first, mid, mid, last, scratch.begin() + lo,
                               [&](int p, int q) { return a[p] < a[q]; });
                    copy_n(scratch.begin() + lo, len, first);
                }
            }
            for (size_t i = len; i <= size_t(n); i += 2 * len) {
                int p = int(i - len);
                root[i] = build_bucket(order, p, int(i));
            }
        }
    }
    Stat query_less(int u, int l, int r, int x) const {
        if (!u || x <= l) return {};
        if (x > r) return {tr[u].cnt, tr[u].sum, tr[u].wsum};
        return less(u, 2U * x);
    }
    Stat get_less(int l, int r, int x) const {
        if (x <= 0) return {};
        int rpos = r + 1, cnt = 0;
        unsigned long long sum = 0, wsum = 0;
        while (l != rpos) {
            if (l < rpos) {
                Stat cur = less(root[rpos], 2U * x);
                cnt += cur.cnt; sum += cur.sum; wsum += cur.wsum;
                rpos -= rpos & -rpos;
            } else {
                Stat cur = less(root[l], 2U * x);
                cnt -= cur.cnt; sum -= cur.sum; wsum -= cur.wsum;
                l -= l & -l;
            }
        }
        return {cnt, static_cast<long long>(sum), static_cast<long long>(wsum)};
    }
    int get_roots(int p, array<int, 64>& ids) const {
        int k = 0;
        for (; p; p -= p & -p) ids[k++] = root[p];
        return k;
    }
    int lt_cnt(int l, int r, T x) const {
        int p = std::lower_bound(vals.begin(), vals.end(), x) - vals.begin();
        return get_less(l, r, p).cnt;
    }
    int le_cnt(int l, int r, T x) const {
        int p = std::upper_bound(vals.begin(), vals.end(), x) - vals.begin();
        return get_less(l, r, p).cnt;
    }
    int cnt_range(int l, int r, T x, T y) const {
        if (y < x) return 0;
        return le_cnt(l, r, y) - lt_cnt(l, r, x);
    }
    int rank(int l, int r, T x) const { return lt_cnt(l, r, x) + 1; }
    T kth(int l, int r, int k) const {
        if (l == r) return vals[a[l]];
        return select<false>(l, r, k);
    }
    T pre_val(int l, int r, T x) const {
        int k = lt_cnt(l, r, x);
        if (k == 0) return NINF;
        return kth(l, r, k);
    }
    T lower_bound(int l, int r, T x) const {
        int k = lt_cnt(l, r, x) + 1;
        if (k > r - l + 1) return INF;
        return kth(l, r, k);
    }
    T upper_bound(int l, int r, T x) const {
        int k = le_cnt(l, r, x) + 1;
        if (k > r - l + 1) return INF;
        return kth(l, r, k);
    }
    T nxt_val(int l, int r, T x) const { return upper_bound(l, r, x); }
    long long sum_lt(int l, int r, T x) const {
        int p = std::lower_bound(vals.begin(), vals.end(), x) - vals.begin();
        return get_less(l, r, p).sum;
    }
    long long sum_le(int l, int r, T x) const {
        int p = std::upper_bound(vals.begin(), vals.end(), x) - vals.begin();
        return get_less(l, r, p).sum;
    }
    long long sum_range(int l, int r, T x, T y) const {
        if (y < x) return 0;
        return static_cast<long long>(static_cast<unsigned long long>(sum_le(l, r, y)) - sum_lt(l, r, x));
    }
    long long weight_lt(int l, int r, T x) const {
        int p = std::lower_bound(vals.begin(), vals.end(), x) - vals.begin();
        return get_less(l, r, p).wsum;
    }
    long long weight_le(int l, int r, T x) const {
        int p = std::upper_bound(vals.begin(), vals.end(), x) - vals.begin();
        return get_less(l, r, p).wsum;
    }
    long long weight_range(int l, int r, T x, T y) const {
        if (y < x) return 0;
        return static_cast<long long>(static_cast<unsigned long long>(weight_le(l, r, y)) - weight_lt(l, r, x));
    }
    long long sum_k_smallest(int l, int r, int k) const {
        if (k == 0) return 0;
        if (l == r) return vals[a[l]];
        return select<true>(l, r, k);
    }
    void set(int p, T x, long long weight) {
        int id = std::lower_bound(vals.begin(), vals.end(), x) - vals.begin();
        if (a[p] == id) return set_weight(p, weight);
        unsigned old_code = 2U * a[p] + 1, code = 2U * id + 1;
        unsigned long long old_sum = vals[a[p]], sum = vals[id], old_weight = w[p];
        for (int i = p + 1; i <= n; i += i & -i)
            root[i] = replace(root[i], old_code, code, old_sum, sum, old_weight, weight);
        a[p] = id;
        w[p] = weight;
    }
    void set(int p, T x) { set(p, x, w[p]); }
    void set_weight(int p, long long weight) {
        if (w[p] == weight) return;
        unsigned long long delta = static_cast<unsigned long long>(weight) - w[p];
        unsigned code = 2U * a[p] + 1;
        for (int i = p + 1; i <= n; i += i & -i) {
            for (int u = root[i]; u;) {
                auto& node = tr[u];
                node.wsum = static_cast<long long>(delta + node.wsum);
                u = code < node.code ? node.ls : node.rs;
            }
        }
        w[p] = weight;
    }

private:
    size_t max_nodes = 0;

    // 叶子用 2*p+1，分叉点用 2*mid。最低位的 1 对应覆盖区间的一半长度。
    static unsigned split(unsigned x, unsigned y) {
        unsigned h = bit_floor(x ^ y);
        return (y & ~(h - 1)) | h;
    }
    int branch(int l, int r, unsigned code) {
        int u = new_node();
        tr[u] = {l, r, tr[l].cnt + tr[r].cnt, code,
                 static_cast<long long>(static_cast<unsigned long long>(tr[l].sum) + tr[r].sum),
                 static_cast<long long>(static_cast<unsigned long long>(tr[l].wsum) + tr[r].wsum)};
        return u;
    }
    int build_bucket(const vector<int>& order, int p, int end) {
        array<int, 32> ls;
        array<unsigned, 32> cuts;
        int size = 0, u = 0;
        unsigned last = 0;
        while (p < end) {
            int id = a[order[p]], first = p;
            unsigned code = 2U * id + 1;
            if (u) {
                unsigned cut = split(last, code), h = cut & -cut;
                while (size && (cuts[size-1] & -cuts[size-1]) < h) {
                    --size;
                    u = branch(ls[size], u, cuts[size]);
                }
                cuts[size] = cut;
                ls[size++] = u;
            }
            unsigned long long weight = 0;
            do { weight += w[order[p++]]; } while (p < end && a[order[p]] == id);
            u = new_node();
            tr[u] = {0, 0, p - first, code, static_cast<long long>(1ULL * (p - first) * vals[id]),
                     static_cast<long long>(weight)};
            last = code;
        }
        while (size) {
            --size;
            u = branch(ls[size], u, cuts[size]);
        }
        return u;
    }
    Stat less(int u, unsigned x) const {
        int cnt = 0;
        unsigned long long sum = 0, wsum = 0;
        while (u) {
            const auto& node = tr[u];
            if (node.code >= x) {
                u = node.ls;
                continue;
            }
            int v = node.code & 1 ? u : node.ls;
            cnt += tr[v].cnt;
            sum += tr[v].sum;
            wsum += tr[v].wsum;
            u = node.rs;
        }
        return {cnt, static_cast<long long>(sum), static_cast<long long>(wsum)};
    }
    void range_roots(int l, int r, array<int, 64>& ls, array<int, 64>& rs,
                     int& ln, int& rn) const {
        while (l != r) {
            if (l < r) rs[rn++] = root[r], r -= r & -r;
            else ls[ln++] = root[l], l -= l & -l;
        }
    }
    // 最高不同位若高于分叉位，x 就在这个节点的值域外。
    static bool outside(unsigned x, unsigned code) {
        return ((x ^ code) >> 1) >= (code & -code);
    }
    static void adjust(Node& node, unsigned long long sum, unsigned long long weight) {
        node.sum = static_cast<long long>(sum + node.sum);
        node.wsum = static_cast<long long>(weight + node.wsum);
    }
    template<bool Insert>
    int edit(int u, unsigned code, unsigned long long sum, unsigned long long weight,
             int delta = Insert ? 1 : -1) {
        if constexpr (Insert) {
            if (!u || outside(code, tr[u].code)) {
                int v = new_node();
                tr[v] = {0, 0, delta, code, static_cast<long long>(sum), static_cast<long long>(weight)};
                if (!u) return v;
                unsigned cut = split(code, tr[u].code);
                return code < tr[u].code ? branch(v, u, cut) : branch(u, v, cut);
            }
        }
        unsigned cut = tr[u].code;
        if (cut == code) {
            tr[u].cnt += delta;
            if constexpr (!Insert) {
                if (!tr[u].cnt) {
                    free_nodes.push_back(u);
                    return 0;
                }
            }
            adjust(tr[u], sum, weight);
            return u;
        }
        bool left = code < cut;
        int v = edit<Insert>(left ? tr[u].ls : tr[u].rs, code, sum, weight, delta);
        auto& node = tr[u];
        if constexpr (!Insert) {
            if (!v) {
                free_nodes.push_back(u);
                return left ? node.rs : node.ls;
            }
        }
        (left ? node.ls : node.rs) = v;
        node.cnt += delta;
        adjust(node, sum, weight);
        return u;
    }
    int replace(int u, unsigned old, unsigned code, unsigned long long old_sum, unsigned long long sum,
                unsigned long long old_w, unsigned long long new_w) {
        unsigned cut = tr[u].code;
        if (outside(code, cut)) {
            if (cut == old && tr[u].cnt == 1) {
                tr[u] = {0, 0, 1, code, static_cast<long long>(sum), static_cast<long long>(new_w)};
                return u;
            }
            u = edit<false>(u, old, 0ULL - old_sum, 0ULL - old_w);
            return edit<true>(u, code, sum, new_w);
        }
        adjust(tr[u], sum - old_sum, new_w - old_w);
        bool left = old < cut;
        if (left == (code < cut)) {
            int v = replace(left ? tr[u].ls : tr[u].rs, old, code, old_sum, sum, old_w, new_w);
            (left ? tr[u].ls : tr[u].rs) = v;
        } else {
            int v = edit<false>(left ? tr[u].ls : tr[u].rs, old, 0ULL - old_sum, 0ULL - old_w);
            int sib = left ? tr[u].rs : tr[u].ls;
            if (!v) {
                free_nodes.push_back(u);
                return edit<true>(sib, code, sum, new_w);
            }
            int w = edit<true>(sib, code, sum, new_w);
            tr[u].ls = left ? v : w;
            tr[u].rs = left ? w : v;
        }
        return u;
    }
    struct Children { int l, r; };
    Children project(int u, unsigned cut) const {
        const auto& node = tr[u];
        if (node.code < cut) return {u, 0};
        if (node.code > cut) return {0, u};
        return {node.ls, node.rs};
    }
    template<bool Sum>
    void project_roots(const array<int, 64>& ids, int n, array<Children, 64>& halves,
                       unsigned cut, int& cnt, unsigned long long& sum) const {
        cnt = 0;
        if constexpr (Sum) sum = 0;
        for (int i = 0; i < n; ++i) {
            halves[i] = project(ids[i], cut);
            int v = halves[i].l;
            cnt += tr[v].cnt;
            if constexpr (Sum) sum += tr[v].sum;
        }
    }
    static int next_roots(array<int, 64>& ids, const array<Children, 64>& halves, int n, bool left) {
        int sz = 0;
        for (int i = 0; i < n; ++i) {
            int v = left ? halves[i].l : halves[i].r;
            ids[sz] = v;
            sz += v != 0;
        }
        return sz;
    }
    template<bool Sum>
    auto select(int l, int r, int k) const {
        array<int, 64> ls, rs;
        int ln = 0, rn = 0;
        range_roots(l, r + 1, ls, rs, ln, rn);
        unsigned long long res = 0;
        unsigned base = 0;
        if (!ln && rn == 1) {
            int u = rs[0];
            while (!(tr[u].code & 1)) {
                int v = tr[u].ls;
                if (k <= tr[v].cnt) u = v;
                else {
                    k -= tr[v].cnt;
                    if constexpr (Sum) res += tr[v].sum;
                    u = tr[u].rs;
                }
            }
            base = tr[u].code;
        } else {
            array<Children, 64> lhalves, rhalves;
            for (unsigned h = bit_floor(2U * (m - 1)); h > 1; h >>= 1) {
                unsigned cut = base + h;
                int lc, rc;
                unsigned long long lw = 0, rw = 0;
                project_roots<Sum>(rs, rn, rhalves, cut, rc, rw);
                project_roots<Sum>(ls, ln, lhalves, cut, lc, lw);
                bool left = k <= rc - lc;
                if (!left) {
                    k -= rc - lc;
                    if constexpr (Sum) res += rw - lw;
                    base = cut;
                }
                rn = next_roots(rs, rhalves, rn, left);
                ln = next_roots(ls, lhalves, ln, left);
                if (!ln && rn == 1) {
                    int u = rs[0];
                    while (!(tr[u].code & 1)) {
                        int v = tr[u].ls;
                        if (k <= tr[v].cnt) u = v;
                        else {
                            k -= tr[v].cnt;
                            if constexpr (Sum) res += tr[v].sum;
                            u = tr[u].rs;
                        }
                    }
                    base = tr[u].code;
                    break;
                }
            }
        }
        if constexpr (Sum) return static_cast<long long>(res + 1ULL * k * vals[base >> 1]);
        else return vals[base >> 1];
    }
};
