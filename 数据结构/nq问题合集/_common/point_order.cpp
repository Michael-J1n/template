#ifndef NQ_POINT_ORDER_CPP
#define NQ_POINT_ORDER_CPP

#include <bits/stdc++.h>
#include "numeric.hpp"
using namespace std;

/*
PointRangeOrder：单点 set/add，区间 kth、下中位数与值域计数。
下标从 0 开始，区间 [l,r] 两端包含，k 从 1 开始。
线段树的每层为各位置分配一个 Treap 节点。在线修改不需要预读值域。
建树 O(n log n)，修改和计数期望 O(log² n)，kth 期望 O(log³ n)。
*/

template<class Value>
struct BasicPointRangeOrder {
    using ll = long long;
    int n = 0;

    BasicPointRangeOrder() = default;
    BasicPointRangeOrder(const vector<ll>& nums) { init(nums); }
    template<class T>
    BasicPointRangeOrder(const vector<T>& nums) { init(nums); }

    void init(const vector<ll>& nums) { init<ll>(nums); }
    template<class T>
    void init(const vector<T>& nums) {
        int size = nq::index_size(nums.size());
        a.assign(nums.begin(), nums.end());
        n = size;
        int levels = n > 1 ? numeric_limits<unsigned>::digits - __builtin_clz(unsigned(n - 1)) : 0;
        pool.resize(size_t(n) * levels);
        roots.resize(n ? size_t(n) * 2 - 1 : 0);
        priorities.resize(levels ? n : 0);
        if (levels == 0) return;

        nq::ull seed = chrono::steady_clock::now().time_since_epoch().count();
        for (int p = 0; p < n; ++p) priorities[p] = uint32_t(nq::hash64(seed + p));
        vector<int> sorted(n), merged(n), stack;
        build(0, 0, n - 1, 0, sorted, merged, stack);
    }

    Value at(int p) const {
        return p >= 0 && p < n ? a[p] : Value{};
    }

    void set(int p, ll v) {
        if (p < 0 || p >= n || a[p] == v) return;
        change(p, Value(v));
    }

    void add(int p, ll delta) {
        if (p < 0 || p >= n || delta == 0) return;
        change(p, Value(nq::from_bits(nq::ull(a[p]) + nq::ull(delta))));
    }

    int count_le(int l, int r, ll x) const { return count_key<true>(l, r, x); }
    int count_lt(int l, int r, ll x) const { return count_key<false>(l, r, x); }
    int count_less(int l, int r, ll x) const { return count_lt(l, r, x); }
    int count_eq(int l, int r, ll x) const { return count_between(l, r, x, x); }

    int count_between(int l, int r, ll lo, ll hi) const {
        if (lo > hi || !normalize(l, r)) return 0;
        if (r - l < scan_limit) {
            return count_if(a.begin() + l, a.begin() + r + 1,
                            [&](Value value) { return lo <= value && value <= hi; });
        }
        int result = 0;
        collect(0, 0, n - 1, 0, l, r, [&](Root root) {
            if (!root.tree) {
                Value value = a[root.p];
                result += lo <= value && value <= hi;
            } else {
                result += rank_between(root, lo, hi);
            }
        });
        return result;
    }

    pair<Value, Value> range_minmax(int l, int r) const {
        Value mn = numeric_limits<Value>::max(), mx = numeric_limits<Value>::lowest();
        if (!normalize(l, r)) return {mn, mx};
        collect(0, 0, n - 1, 0, l, r, [&](Root root) {
            mn = min(mn, extreme(root, true));
            mx = max(mx, extreme(root, false));
        });
        return {mn, mx};
    }

    template<class Emit>
    void for_each_value(int l, int r, Emit&& emit) const {
        if (!normalize(l, r)) return;
        for (int p = l; p <= r; ++p) emit(a[p]);
    }

    template<class Emit>
    void visit_frequencies(int l, int r, Emit&& emit) const {
        for_each_value(l, r, [&](Value value) { emit(value, 1); });
    }

    Value kth_smallest(int l, int r, int k) const {
        if (!normalize(l, r)) return 0;
        int len = r - l + 1;
        if (k < 1 || k > len) return 0;
        if (k == 1 || k == len) {
            Value best = k == 1 ? numeric_limits<Value>::max() : numeric_limits<Value>::lowest();
            collect(0, 0, n - 1, 0, l, r, [&](Root root) {
                Value value = extreme(root, k == 1);
                best = k == 1 ? min(best, value) : max(best, value);
            });
            return best;
        }
        if (len <= small_query) {
            array<Value, small_query> values;
            copy_n(a.begin() + l, len, values.begin());
            return select_small(values, len, k);
        }
        array<Root, max_parts> parts;
        int used = 0;
        collect(0, 0, n - 1, 0, l, r, [&](Root root) { parts[used++] = root; });
        return select(parts.data(), parts.data() + used, k);
    }

    // Each supplied closed interval contributes its multiplicities.
    template<class Ranges>
    Value kth_smallest(const Ranges& intervals, int k) const {
        if (k < 1) return 0;
        array<Root, max_parts> local;
        vector<Root> parts;
        int used = 0;
        auto append = [&](int l, int r) {
            collect(0, 0, n - 1, 0, l, r, [&](Root root) {
                if (used < max_parts) {
                    local[used++] = root;
                } else {
                    if (parts.empty()) parts.assign(local.begin(), local.end());
                    parts.push_back(root);
                }
            });
        };
        array<pair<int, int>, small_query> small;
        int short_parts = 0;
        ll len = 0;
        for (auto [l, r] : intervals) {
            if (!normalize(l, r)) continue;
            len += r - l + 1;
            if (len <= small_query) {
                small[short_parts++] = {l, r};
                continue;
            }
            for (int j = 0; j < short_parts; ++j) append(small[j].first, small[j].second);
            short_parts = 0;
            append(l, r);
        }
        if (k > len) return 0;
        if (len <= small_query) {
            array<Value, small_query> values;
            auto out = values.begin();
            for (int j = 0; j < short_parts; ++j) {
                auto [l, r] = small[j];
                out = copy_n(a.begin() + l, r - l + 1, out);
            }
            return select_small(values, static_cast<int>(len), k);
        }
        const Root* first = parts.empty() ? local.data() : parts.data();
        const Root* last = first + (parts.empty() ? used : parts.size());
        if (k == 1 || k == len) {
            Value best = k == 1 ? numeric_limits<Value>::max() : numeric_limits<Value>::lowest();
            for (auto part = first; part != last; ++part) {
                Value value = extreme(*part, k == 1);
                best = k == 1 ? min(best, value) : max(best, value);
            }
            return best;
        }
        return select(first, last, k);
    }

    Value kth_largest(int l, int r, int k) const {
        if (!normalize(l, r)) return 0;
        int len = r - l + 1;
        if (k < 1 || k > len) return 0;
        return kth_smallest(l, r, len - k + 1);
    }

    Value median(int l, int r) const {
        if (!normalize(l, r)) return 0;
        int len = r - l + 1;
        return kth_smallest(l, r, len / 2 + len % 2);
    }

private:
    struct Node { int left, right, size; };
    struct Root {
        const Node* tree;
        int p;
    };
    static constexpr int max_parts = 2 * numeric_limits<int>::digits + 1;
    static constexpr int scan_limit = 32, small_query = 64;

    vector<Value> a;
    vector<uint32_t> priorities;
    vector<Node> pool;
    vector<int> roots;

    bool normalize(int& l, int& r) const {
        l = max(l, 0);
        r = min(r, n - 1);
        return l <= r;
    }

    Node* level(int d) { return pool.data() + size_t(d) * n; }
    const Node* level(int d) const { return pool.data() + size_t(d) * n; }

    static bool key_less(ll value, int p, ll other, int q) {
        return value < other || (value == other && p < q);
    }

    bool higher_priority(int p, int q) const {
        return priorities[p] < priorities[q] || (priorities[p] == priorities[q] && p < q);
    }

    static int size(const Node* tree, int p) { return p < 0 ? 0 : tree[p].size; }

    static void pull(Node* tree, int p) {
        tree[p].size = 1 + size(tree, tree[p].left) + size(tree, tree[p].right);
    }

    void build(size_t u, int lo, int hi, int depth,
               vector<int>& sorted, vector<int>& merged, vector<int>& stack) {
        if (lo == hi) {
            sorted[lo] = lo;
            return;
        }
        int mid = lo + (hi - lo) / 2;
        build(u + 1, lo, mid, depth + 1, sorted, merged, stack);
        build(u + size_t(mid - lo + 1) * 2, mid + 1, hi, depth + 1,
              sorted, merged, stack);
        // Stable merge orders equal values by original position.
        std::merge(sorted.begin() + lo, sorted.begin() + mid + 1,
                   sorted.begin() + mid + 1, sorted.begin() + hi + 1, merged.begin() + lo,
                   [&](int p, int q) { return a[p] < a[q]; });

        Node* tree = level(depth);
        for (int i = lo; i <= hi; ++i) {
            int p = sorted[i] = merged[i];
            tree[p] = {-1, -1, 1};
            while (!stack.empty() && higher_priority(p, stack.back())) {
                tree[p].left = stack.back();
                stack.pop_back();
                pull(tree, tree[p].left);
            }
            if (!stack.empty()) tree[stack.back()].right = p;
            stack.push_back(p);
        }
        roots[u] = stack.front();
        while (!stack.empty()) {
            pull(tree, stack.back());
            stack.pop_back();
        }
    }

    static int rotate_left(Node* tree, int u) {
        int p = tree[u].right;
        tree[u].right = tree[p].left;
        tree[p].left = u;
        pull(tree, u);
        return p;
    }

    static int rotate_right(Node* tree, int u) {
        int p = tree[u].left;
        tree[u].left = tree[p].right;
        tree[p].right = u;
        pull(tree, u);
        return p;
    }

    int insert(Node* tree, int u, int p) {
        if (u < 0) return p;
        if (key_less(a[p], p, a[u], u)) {
            tree[u].left = insert(tree, tree[u].left, p);
            if (higher_priority(tree[u].left, u)) u = rotate_right(tree, u);
        } else {
            tree[u].right = insert(tree, tree[u].right, p);
            if (higher_priority(tree[u].right, u)) u = rotate_left(tree, u);
        }
        pull(tree, u);
        return u;
    }

    int merge(Node* tree, int p, int q) {
        if (p < 0 || q < 0) return p < 0 ? q : p;
        if (higher_priority(p, q)) {
            tree[p].right = merge(tree, tree[p].right, q);
            pull(tree, p);
            return p;
        }
        tree[q].left = merge(tree, p, tree[q].left);
        pull(tree, q);
        return q;
    }

    int erase(Node* tree, int u, int p) {
        if (u == p) return merge(tree, tree[u].left, tree[u].right);
        if (key_less(a[p], p, a[u], u)) {
            tree[u].left = erase(tree, tree[u].left, p);
        } else {
            tree[u].right = erase(tree, tree[u].right, p);
        }
        pull(tree, u);
        return u;
    }

    void change(int p, Value value) { change(0, 0, n - 1, 0, p, value); }

    void change(size_t u, int lo, int hi, int depth, int p, Value value) {
        if (lo == hi) {
            a[p] = value;
            return;
        }
        // Remove the old key on the way down and insert the new key on the way back.
        Node* tree = level(depth);
        int kept = erase(tree, roots[u], p);
        int mid = lo + (hi - lo) / 2;
        if (p <= mid) change(u + 1, lo, mid, depth + 1, p, value);
        else change(u + size_t(mid - lo + 1) * 2, mid + 1, hi, depth + 1, p, value);
        tree[p] = {-1, -1, 1};
        roots[u] = insert(tree, kept, p);
    }

    template<class Emit>
    void collect(size_t u, int lo, int hi, int depth, int l, int r, Emit&& emit) const {
        if (l <= lo && hi <= r) {
            emit(lo == hi ? Root{nullptr, lo} : Root{level(depth), roots[u]});
            return;
        }
        int mid = lo + (hi - lo) / 2;
        if (l <= mid) collect(u + 1, lo, mid, depth + 1, l, r, emit);
        if (r > mid) collect(u + size_t(mid - lo + 1) * 2, mid + 1, hi, depth + 1, l, r, emit);
    }

    int rank(Root root, ll value, int p) const {
        if (!root.tree) return key_less(a[root.p], root.p, value, p);
        int result = 0;
        while (root.p >= 0) {
            const Node& node = root.tree[root.p];
            if (key_less(a[root.p], root.p, value, p)) {
                result += 1 + size(root.tree, node.left);
                root.p = node.right;
            } else {
                root.p = node.left;
            }
        }
        return result;
    }

    int rank_between(Root root, ll lo, ll hi) const {
        while (root.p >= 0) {
            const Node& node = root.tree[root.p];
            Value value = a[root.p];
            if (value < lo) {
                root.p = node.right;
            } else if (value > hi) {
                root.p = node.left;
            } else {
                return 1 + size(root.tree, node.left) - rank_value<false>({root.tree, node.left}, lo)
                         + rank_value<true>({root.tree, node.right}, hi);
            }
        }
        return 0;
    }

    template<bool Inclusive>
    int rank_value(Root root, ll value) const {
        auto accepts = [&](Value x) { return Inclusive ? x <= value : x < value; };
        if (!root.tree) return accepts(a[root.p]);
        int result = 0;
        while (root.p >= 0) {
            const Node& node = root.tree[root.p];
            if (accepts(a[root.p])) {
                result += 1 + size(root.tree, node.left);
                root.p = node.right;
            } else {
                root.p = node.left;
            }
        }
        return result;
    }

    template<bool Inclusive>
    int count_key(int l, int r, ll value) const {
        if (!normalize(l, r)) return 0;
        if (r - l < scan_limit) {
            return count_if(a.begin() + l, a.begin() + r + 1,
                            [&](Value x) { return Inclusive ? x <= value : x < value; });
        }
        int result = 0;
        collect(0, 0, n - 1, 0, l, r, [&](Root root) { result += rank_value<Inclusive>(root, value); });
        return result;
    }

    static Value select_small(array<Value, small_query>& values, int len, int k) {
        nth_element(values.begin(), values.begin() + k - 1, values.begin() + len);
        return values[k - 1];
    }

    Value extreme(Root root, bool minimum) const {
        if (!root.tree) return a[root.p];
        for (;;) {
            const Node& node = root.tree[root.p];
            int next = minimum ? node.left : node.right;
            if (next < 0) return a[root.p];
            root.p = next;
        }
    }

    Value select_root(Root root, int k) const {
        if (!root.tree) return a[root.p];
        for (;;) {
            const Node& node = root.tree[root.p];
            int left_size = size(root.tree, node.left);
            if (k <= left_size) {
                root.p = node.left;
            } else if (k == left_size + 1) {
                return a[root.p];
            } else {
                k -= left_size + 1;
                root.p = node.right;
            }
        }
    }

    Value select(const Root* first, const Root* last, int k) const {
        if (last - first == 1) return select_root(*first, k);
        if (n == 1) return a[0];
        // The global Treap supplies actual (value, position) pivots for the union.
        const Node* global = level(0);
        Value result{};
        for (int p = roots[0]; p >= 0;) {
            const Node& node = global[p];
            Value value = a[p];
            ll count = 0;
            for (const Root* part = first; part != last && count < k; ++part) {
                count += rank(*part, value, p + 1);
            }
            if (count >= k) {
                result = value;
                p = node.left;
            } else {
                p = node.right;
            }
        }
        return result;
    }
};

using PointRangeOrder = BasicPointRangeOrder<long long>;

#endif
