#include <bits/stdc++.h>
using namespace std;

/**
 * 线段树套树状数组【动态二维点修改与矩形计数】
 * 将数组元素表示为二维点 (i, a[i])，点坐标固定，动态维护每个点的权值。
 * 下标 0-based；查询区间均为闭区间。
 *
 * 支持操作：
 * add(p, v)：点 (p, a[p]) 的权值增加 v；
 * query(l, r, vl, vr)：查询 l <= i <= r 且 vl <= a[i] <= vr 的点权和。
 *
 * 适用：动态逆序对、动态二维偏序、区间值域计数、元素动态加入与删除。
 *
 * 复杂度：
 * 建树 O(n log n)，修改查询均 O(log^2 n)；空间 O(n log n)
 * 大值域结点每 64 个父秩维护两个子序列位图和前缀样本。
 * 权值桶和返回值保持 int，要求查询结果能用 int 表示。
 */
struct SegBIT {
    int n;
    vector<int> a;
    vector<vector<int>> xs, bit;
    SegBIT(const vector<int>& a) : n(a.size()), a(a),
        xs(n ? 2 * bit_ceil(size_t(n)) : 0), bit(xs.size()) {
        if (n) build(1, 0, n - 1);
    }
    void build(int u, int l, int r) {
        directory.clear();
        words.clear();
        if (u == 1) {
            size_t top = 1;
            for (size_t span = r - l + 1; span >= rank_minimum; span = (span + 1) / 2) top <<= 1;
            directory.resize(top);
        }
        build_tree(u, l, r);
        words.shrink_to_fit();
    }
    void bit_add(int u, int x, int v) {
        add_at_rank(u, lower(u, x), v);
    }
    int bit_query(int u, int x) const {
        const auto& values = xs[u];
        int last = upper_bound(values.begin(), values.end(), x) - values.begin();
        return int(prefix(u, last));
    }
    int bit_query(int u, int l, int r) const {
        if (l > r || xs[u].empty()) return 0;
        auto [first, last] = bounds(u, l, r);
        return int(prefix(u, last) - prefix(u, first));
    }
    void add(int u, int l, int r, int p, int v) {
        int x = a[p], pos = lower(u, x);
        for (;;) {
            add_at_rank(u, pos, v);
            if (l == r) return;
            int mid = l + ((r - l) >> 1);
            bool right = p > mid;
            int child = 2 * u + right;
            if (mapped(u)) pos = child_rank(u, child, pos, right);
            else pos = lower(child, x);
            if (right) l = mid + 1;
            else r = mid;
            u = child;
        }
    }
    int query(int u, int l, int r, int ql, int qr, int vl, int vr) const {
        if (vl > vr) return 0;
        return int(query_values(u, l, r, ql, qr, vl, vr));
    }
    void add(int p, int v) { add(1, 0, n - 1, p, v); }
    int query(int l, int r, int vl, int vr) const {
        if (l > r || vl > vr) return 0;
        return query(1, 0, n - 1, l, r, vl, vr);
    }

private:
    static constexpr size_t rank_minimum = 128;
    static constexpr int query_minimum = 64;
    static constexpr size_t identity = numeric_limits<size_t>::max();

    struct Word {
        uint64_t mask[2];
        int before[2];
    };
    vector<size_t> directory;
    vector<Word> words;

    void build_tree(int u, int l, int r) {
        if (l == r) {
            xs[u] = {a[l]};
            bit[u].assign(2, 0);
            return;
        }
        int mid = l + ((r - l) >> 1);
        build_tree(u << 1, l, mid);
        build_tree(u << 1 | 1, mid + 1, r);
        const auto& x = xs[u << 1];
        const auto& y = xs[u << 1 | 1];
        auto& merged = xs[u];
        merged.clear();
        merged.reserve(x.size() + y.size());
        if (size_t(u) < directory.size() && x.size() + y.size() >= rank_minimum) {
            size_t start = words.size();
            size_t i = 0, j = 0;
            while (i < x.size() || j < y.size()) {
                bool left = j == y.size() || (i < x.size() && x[i] <= y[j]);
                bool right = i == x.size() || (j < y.size() && y[j] <= x[i]);
                int k = merged.size() & 63;
                if (!k) words.push_back({{0, 0}, {int(i), int(j)}});
                auto& word = words.back();
                if (left) word.mask[0] |= uint64_t(1) << k;
                if (right) word.mask[1] |= uint64_t(1) << k;
                merged.push_back(left ? x[i] : y[j]);
                i += left;
                j += right;
            }
            if (merged.size() == x.size() && merged.size() == y.size()) {
                directory[u] = identity;
                words.resize(start);
            } else if (merged.size() < rank_minimum) {
                words.resize(start);
            } else {
                // 父前缀覆盖整张表时，直接取子表大小。
                directory[u] = start + 1;
            }
        } else {
            set_union(x.begin(), x.end(), y.begin(), y.end(), back_inserter(merged));
        }
        bit[u].assign(merged.size() + 1, 0);
    }

    bool mapped(int u) const { return size_t(u) < directory.size() && directory[u]; }

    static int ones(uint64_t word) {
#if defined(__x86_64__) && !defined(__POPCNT__)
        word -= (word >> 1) & 0x5555555555555555ULL;
        word = (word & 0x3333333333333333ULL) + ((word >> 2) & 0x3333333333333333ULL);
        word = (word + (word >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
        return int((word * 0x0101010101010101ULL) >> 56);
#else
        return __builtin_popcountll(word);
#endif
    }

    int child_rank(int u, int child, int pos, bool right) const {
        size_t map = directory[u];
        if (map == identity || !pos) return pos;
        if (size_t(pos) == xs[u].size()) return xs[child].size();
        const auto& w = words[map - 1 + (unsigned(pos) >> 6)];
        uint64_t mask = (uint64_t(1) << (pos & 63)) - 1;
        return w.before[right] + ones(w.mask[right] & mask);
    }

    int lower(int u, int x) const {
        const auto& values = xs[u];
        return lower_bound(values.begin(), values.end(), x) - values.begin();
    }

    pair<int, int> bounds(int u, int vl, int vr) const {
        const auto& values = xs[u];
        if (vr < values.front() || vl > values.back()) return {0, 0};
        int first = vl <= values.front() ? 0 : lower(u, vl);
        int last = vr >= values.back() ? values.size() :
            upper_bound(values.begin() + first, values.end(), vr) - values.begin();
        return {first, last};
    }

    void add_at_rank(int u, int pos, int v) {
        auto& tree = bit[u];
        for (size_t i = size_t(pos) + 1; i < tree.size(); i += i & -i) {
            tree[i] = int(unsigned(tree[i]) + unsigned(v));
        }
    }

    unsigned prefix(int u, int pos) const {
        unsigned res = 0;
        const auto& tree = bit[u];
        for (int i = pos; i; i &= i - 1) res += unsigned(tree[i]);
        return res;
    }

    unsigned query_values(int u, int l, int r, int ql, int qr, int vl, int vr) const {
        if (ql <= l && r <= qr) {
            auto [first, last] = bounds(u, vl, vr);
            return prefix(u, last) - prefix(u, first);
        }
        int mid = l + ((r - l) >> 1);
        if (qr <= mid) return query_values(u << 1, l, mid, ql, qr, vl, vr);
        if (ql > mid) return query_values(u << 1 | 1, mid + 1, r, ql, qr, vl, vr);
        if (qr - ql + 1 >= query_minimum && mapped(u)) {
            auto [first, last] = bounds(u, vl, vr);
            return query_ranks(u, l, r, ql, qr, vl, vr, first, last);
        }
        return query_values(u << 1, l, mid, ql, qr, vl, vr)
             + query_values(u << 1 | 1, mid + 1, r, ql, qr, vl, vr);
    }

    unsigned query_ranks(int u, int l, int r, int ql, int qr,
                         int vl, int vr, int first, int last) const {
        if (first == last) return 0;
        if (ql <= l && r <= qr) return prefix(u, last) - prefix(u, first);
        if (!mapped(u)) return query_values(u, l, r, ql, qr, vl, vr);
        int mid = l + ((r - l) >> 1);
        unsigned res = 0;
        if (ql <= mid) {
            int child = u << 1;
            res += query_ranks(child, l, mid, ql, qr, vl, vr,
                               child_rank(u, child, first, false), child_rank(u, child, last, false));
        }
        if (qr > mid) {
            int child = u << 1 | 1;
            res += query_ranks(child, mid + 1, r, ql, qr, vl, vr,
                               child_rank(u, child, first, true), child_rank(u, child, last, true));
        }
        return res;
    }
};