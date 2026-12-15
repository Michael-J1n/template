#ifndef NQ_MAX_SUBARRAY_ADD_CPP
#define NQ_MAX_SUBARRAY_ADD_CPP

#include <bits/stdc++.h>
#include "max_subarray_node.hpp"
using namespace std;

/*
RangeAddMaxSubarray：区间加 + 区间最大非空子段和，0-based，闭区间 [l,r]。
分块，每块用凸壳维护各长度的前缀、后缀和最优子段，树状数组维护整块加的差分。
令 m = ceil(n/B)，k 为操作区间长度。建表 O(n log(B+1))，修改 O(B log(B+1)+log(m+1))。
查询 O(B + log(m+1) + (k/B) log(B+1))，空间 O(n)。
B 可手动指定。默认取 (n*log n)^(1/3) 左右，兼顾修改和查询。
*/

struct RangeAddMaxSubarray {
    using ll = long long;
    using ull = nq::ull;
    using Node = nq::MaxSubarrayNode;
    static constexpr ll NEG = Node::NEG;

private:
    struct Line {
        ll intercept;
        ll first;
        int length;
    };

    struct Hull {
        vector<Line> lines;

        static bool switch_at(const Line& old, int length, ll intercept, ll base, ll& first) {
            // 切换位置为 base + ceil((old.b-new.b)/(new.k-old.k))。
            // 以块首实际值为坐标，所以只需要保留 ll 范围内的切换位置。
            ull slope_delta = ull(length - old.length);
            if (old.intercept < intercept) {
                ull diff = ull(intercept) - ull(old.intercept);
                ull q = slope_delta == 1 ? diff : diff / slope_delta;
                first = q >= ull(base) - ull(NEG) ? NEG : nq::from_bits(ull(base) - q);
                return true;
            }
            ull diff = ull(old.intercept) - ull(intercept);
            ull q = slope_delta == 1 ? diff : diff / slope_delta + (diff % slope_delta != 0);
            if (q > ull(LLONG_MAX) - ull(base)) return false;
            first = nq::from_bits(ull(base) + q);
            return true;
        }
        void append(int length, ll intercept, ll base) {
            ll first = NEG;
            while (!lines.empty()) {
                if (!switch_at(lines.back(), length, intercept, base, first)) return;
                if (lines.back().first < first) break;
                lines.pop_back();
            }
            lines.push_back({intercept, first, length});
        }
        ll get(ll first, ull bits) const {
            size_t l = 0, r = lines.size() - 1;
            while (l < r) {
                size_t mid = l + (r - l + 1) / 2;
                if (first < lines[mid].first) r = mid - 1;
                else l = mid;
            }
            const Line& line = lines[l];
            return nq::from_bits(ull(line.intercept) + ull(line.length) * bits);
        }
    };

    struct Hulls {
        ll sum = 0;
        Hull pref, suff, best;
    };
    struct Block {
        ll first = 0;
        bool uniform = false;
        Hulls hulls;
    };
    struct Candidate {
        ll intercept;
        int length;
    };
    struct MergeWorkspace {
        Hulls left, right;
        vector<Candidate> crossing;
    };

    static constexpr int direct_limit = 48;
    int n = 0, B = 1;
    vector<ll> a;
    vector<Block> blocks;
    vector<Node> base;
    vector<ull> difference, shift_tree;
    vector<ull> prefix;
    vector<MergeWorkspace> workspace;

    int id(int i) const { return i / B; }
    int left(int b) const { return b * B; }
    int length(int b) const { return min(B, n - left(b)); }
    int right(int b) const { return left(b) + length(b) - 1; }
    ull shift_bits(int b) const {
        ull shift = 0;
        for (size_t i = size_t(b) + 1; i; i &= i - 1) shift += shift_tree[i];
        return shift;
    }
    void shift_suffix(int b, ull bits) {
        if (size_t(b) == difference.size()) return;
        difference[b] += bits;
        for (size_t i = size_t(b) + 1; i < shift_tree.size(); i += i & -i) shift_tree[i] += bits;
    }
    void shift_range(int l, int r, ull bits) {
        if (l > r) return;
        shift_suffix(l, bits);
        shift_suffix(r + 1, 0 - bits);
    }

    void build_monotone(int l, int len, ll base, bool increasing, Hulls& out) {
        // 单调区间的最优定长子段始终贴着同一端。
        ll pref = 0, suff = 0;
        out.pref.lines.clear();
        out.suff.lines.clear();
        for (int k = 1; k <= len; ++k) {
            pref += a[l + k - 1];
            suff += a[l + len - k];
            out.pref.append(k, pref, base);
            out.suff.append(k, suff, base);
        }
        out.sum = pref;
        out.best.lines = increasing ? out.suff.lines : out.pref.lines;
    }
    void build_direct(int l, int len, ll base, Hulls& out) {
        for (int i = 0; i < len; ++i) prefix[i + 1] = prefix[i] + ull(a[l + i]);
        out.sum = nq::from_bits(prefix[len]);
        out.pref.lines.clear();
        out.suff.lines.clear();
        out.best.lines.clear();
        for (int k = 1; k <= len; ++k) {
            ll pref = nq::from_bits(prefix[k]);
            ll suff = nq::from_bits(prefix[len] - prefix[len - k]);
            out.pref.append(k, pref, base);
            out.suff.append(k, suff, base);
            ll best = pref;
            for (int j = 1; j <= len - k; ++j) best = max(best, nq::from_bits(prefix[j + k] - prefix[j]));
            out.best.append(k, best, base);
        }
    }
    static void concatenate(Hull& out, const Hull& inside, const Hull& beyond,
            int inside_len, ll inside_sum, ll base) {
        out.lines = inside.lines;
        for (const Line& line : beyond.lines) {
            out.append(inside_len + line.length, inside_sum + line.intercept, base);
        }
    }
    static void crossing_lines(const vector<Line>& a, const vector<Line>& b, vector<Candidate>& out) {
        // 相同横坐标下分别取两侧最优。扫描切换位置即可列出所有会相遇的线对。
        out.clear();
        size_t i = 0, j = 0;
        for (;;) {
            out.push_back({a[i].intercept + b[j].intercept, a[i].length + b[j].length});
            if (i + 1 == a.size()) {
                if (j + 1 == b.size()) break;
                ++j;
            } else if (j + 1 == b.size()) {
                ++i;
            } else {
                ll next_a = a[i + 1].first, next_b = b[j + 1].first;
                i += next_a <= next_b;
                j += next_b <= next_a;
            }
        }
    }
    static void best_hull(Hull& out, const vector<Line>& a, const vector<Line>& b,
            const vector<Candidate>& crossing, ll base) {
        // 三组候选的斜率已递增；同长度只保留截距最大的线。
        out.lines.clear();
        size_t i = 0, j = 0, k = 0;
        for (;;) {
            int from_a = i < a.size() ? a[i].length : INT_MAX;
            int from_b = j < b.size() ? b[j].length : INT_MAX;
            int from_crossing = k < crossing.size() ? crossing[k].length : INT_MAX;
            int length = min(min(from_a, from_b), from_crossing);
            if (length == INT_MAX) break;
            ll intercept = NEG;
            if (from_a == length) intercept = a[i++].intercept;
            if (from_b == length) intercept = max(intercept, b[j++].intercept);
            if (from_crossing == length) intercept = max(intercept, crossing[k++].intercept);
            out.append(length, intercept, base);
        }
    }
    void build_hulls(int l, int len, ll base, Hulls& out, int depth) {
        bool increasing = a[l] <= a[l + len - 1];
        const ll* start = a.data() + l;
        if (increasing ? is_sorted(start, start + len) : is_sorted(start, start + len, greater<ll>{})) {
            build_monotone(l, len, base, increasing, out);
            return;
        }
        if (len <= direct_limit) {
            build_direct(l, len, base, out);
            return;
        }
        int left_len = len / 2, right_len = len - left_len;
        auto& [left, right, crossing] = workspace[depth];
        build_hulls(l, left_len, base, left, depth + 1);
        build_hulls(l + left_len, right_len, base, right, depth + 1);
        out.sum = left.sum + right.sum;
        concatenate(out.pref, left.pref, right.pref, left_len, left.sum, base);
        concatenate(out.suff, right.suff, left.suff, right_len, right.sum, base);
        crossing_lines(left.suff.lines, right.pref.lines, crossing);
        best_hull(out.best, left.best.lines, right.best.lines, crossing, base);
    }
    void rebuild(int b) {
        Block& block = blocks[b];
        int l = left(b), len = length(b);
        ll first = block.first = a[l];
        block.uniform = all_of(a.begin() + l + 1, a.begin() + l + len,
            [&](ll v) { return v == first; });
        if (block.uniform) return;
        build_hulls(l, len, first, block.hulls, 0);
        const Hulls& hulls = block.hulls;
        base[b] = {hulls.sum, hulls.pref.get(first, 0), hulls.suff.get(first, 0), hulls.best.get(first, 0), len};
    }
    void add_partial(int b, int l, int r, ll v) {
        if (ull shift = shift_bits(b)) {
            int end = right(b);
            ull updated = shift + ull(v);
            for (int i = left(b); i < l; ++i) a[i] = nq::from_bits(ull(a[i]) + shift);
            for (int i = l; i <= r; ++i) a[i] = nq::from_bits(ull(a[i]) + updated);
            for (int i = r + 1; i <= end; ++i) a[i] = nq::from_bits(ull(a[i]) + shift);
            shift_range(b, b, 0 - shift);
        } else {
            for (int i = l; i <= r; ++i) a[i] += v;
        }
        rebuild(b);
    }
    Node block_node(int b, ull bits) const {
        const Block& block = blocks[b];
        if (!bits && !block.uniform) return base[b];
        int len = length(b);
        ll first = nq::from_bits(ull(block.first) + bits);
        if (block.uniform) return nq::constant_max_subarray(first, len);

        const Hulls& hulls = block.hulls;
        return {
            nq::from_bits(ull(hulls.sum) + ull(len) * bits),
            hulls.pref.get(first, bits),
            hulls.suff.get(first, bits),
            hulls.best.get(first, bits),
            len
        };
    }
    template<bool Shifted>
    Node scan_values(int l, int r, ull shift) const {
        auto value = [&](int i) {
            if constexpr (Shifted) return nq::from_bits(ull(a[i]) + shift);
            else return a[i];
        };
        Node out = single(value(l));
        for (int i = l + 1; i <= r; ++i) {
            ll v = value(i);
            out.sum += v;
            out.pref = max(out.pref, out.sum);
            out.suff = max(v, out.suff + v);
            out.best = max(out.best, out.suff);
        }
        out.len = r - l + 1;
        return out;
    }
    Node scan(int l, int r, int b, ull shift) const {
        if (blocks[b].uniform) return nq::constant_max_subarray(nq::from_bits(ull(a[l]) + shift), r - l + 1);
        return shift ? scan_values<true>(l, r, shift) : scan_values<false>(l, r, 0);
    }

public:
    RangeAddMaxSubarray() = default;
    RangeAddMaxSubarray(const vector<ll>& a, int B = 0) { init(a, B); }

    Node empty() const { return {}; }
    Node single(ll v) const { return nq::single_max_subarray(v); }
    Node merge(const Node& a, const Node& b) const { return nq::merge_max_subarray(a, b); }

    int default_block(int n) const {
        double size = max(1, n);
        return max(16, int(cbrt(size * max(1.0, log2(size)) / 3.0)));
    }
    void init(const vector<ll>& nums, int block_size = 0) {
        n = nq::index_size(nums.size());
        B = min(block_size > 0 ? block_size : default_block(n), max(1, n));
        int m = n / B + (n % B != 0);
        a = nums;
        blocks.resize(m);
        base.resize(m);
        difference.assign(m, 0);
        shift_tree.assign(size_t(m) + 1, 0);
        prefix.resize(size_t(min(B, direct_limit)) + 1);
        int depth = 0;
        for (int len = B; len > direct_limit; len = (len + 1) / 2) ++depth;
        workspace.resize(depth);
        for (int b = 0; b < m; ++b) rebuild(b);
    }
    void add(int l, int r, ll v) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r || !v) return;
        int first = id(l), last = id(r);
        if (first == last) {
            if (l == left(first) && r == right(first)) shift_range(first, first, ull(v));
            else add_partial(first, l, r, v);
            return;
        }
        if (l != left(first)) {
            add_partial(first, l, right(first), v);
            ++first;
        }
        if (r != right(last)) {
            add_partial(last, left(last), r, v);
            --last;
        }
        shift_range(first, last, ull(v));
    }
    Node query(int l, int r) const {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return {};
        int first = id(l), last = id(r);
        ull shift = shift_bits(first);
        if (first == last) {
            return l == left(first) && r == right(first) ? block_node(first, shift) : scan(l, r, first, shift);
        }

        Node out;
        if (l != left(first)) {
            out = scan(l, right(first), first, shift);
            shift += difference[++first];
        }
        for (int b = first; b < last; ++b) {
            out = merge(out, block_node(b, shift));
            shift += difference[b + 1];
        }
        return merge(out, r == right(last) ? block_node(last, shift) : scan(left(last), r, last, shift));
    }
    ll range_max_subarray(int l, int r) const { return query(l, r).best; }
};

#endif
