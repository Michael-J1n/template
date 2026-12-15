#pragma once

#include <algorithm>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "numeric.hpp"

namespace nq {

namespace lis_detail {

class PatienceTails {
    static constexpr size_t inline_capacity = 64;
    ll small[inline_capacity];
    std::unique_ptr<ll[]> heap;
    ll* first = small;
    ll* end = small;
    ll* limit = small + inline_capacity;

    void grow() {
        size_t used = size_t(end - first);
        auto next = std::unique_ptr<ll[]>(new ll[used * 2]);
        std::copy_n(first, used, next.get());
        heap = std::move(next);
        first = heap.get();
        end = first + used;
        limit = first + used * 2;
    }

    void append(ll value) {
        if (end == limit) grow();
        *end++ = value;
    }

    // The back element bounds the search. Use a uniform step count to avoid
    // branching on each comparison with an interior pile.
    static ll* pile(ll* pos, ll* last, ll value) {
        for (size_t span = size_t(last - pos); span > 1;) {
            size_t half = span / 2;
            pos += pos[half] < value ? half : 0;
            span -= half;
        }
        return pos + (*pos < value);
    }

public:
    PatienceTails() = default;
    PatienceTails(const PatienceTails&) = delete;
    PatienceTails& operator=(const PatienceTails&) = delete;

    int size() const { return int(end - first); }

    void push(ll value) {
        if (end == first || value > end[-1]) {
            append(value);
        } else if (value <= *first) {
            *first = value;
        } else {
            *pile(first + 1, end - 1, value) = value;
        }
    }

    void push_increasing(ll value, size_t& next) {
        if (end == first || value > end[-1]) {
            append(value);
            next = size_t(end - first);
            return;
        }
        ll* p = first + next;
        if (*p < value) {
            size_t width = size_t(end - 1 - p), jump = 1;
            while (jump < width && p[jump] < value) jump *= 2;
            p = pile(p + jump / 2, p + std::min(jump, width), value);
        }
        *p = value;
        next = size_t(p - first + 1);
    }

    bool try_nonincreasing(ll maximum, ll minimum) {
        if (end == first || minimum > end[-1]) {
            append(minimum);
            return true;
        }
        if (maximum <= *first) {
            *first = minimum;
            return true;
        }
        if (maximum > end[-1]) return false;
        auto pos = pile(first, end - 1, minimum);
        if (maximum > *pos) return false;
        // All values fit the same patience pile and cannot extend each other.
        *pos = minimum;
        return true;
    }
};

}  // namespace lis_detail

// 严格递增子序列长度。0-based，闭区间 [l,r]。空区间返回 0。
// 固定大小的叶块 + 懒标记线段树。建树 O(n)，修改 O(log n)。
// 查询最坏 O(log n + k log(L+1))，k 为区间长度，L 为答案。
class DynamicRangeLIS {
    template<bool> friend class NqStaticTreePathLIS;

    static constexpr int block_size = 64;
    static constexpr unsigned nondecreasing = 1, nonincreasing = 2;
    static constexpr unsigned constant_order = nondecreasing | nonincreasing;

    struct Shape {
        ll first, last;
        // Equal-value runs on a monotone interval, or zero on a mixed interval.
        int runs;
        unsigned order;

        bool constant() const { return order == constant_order; }
    };

    struct Steps {
        uint64_t rises = 0, falls = 0;

        static uint64_t mask(int l, int r) { return (uint64_t(1) << r) - (uint64_t(1) << l); }

        void set(int i, ll x, ll y) {
            uint64_t bit = uint64_t(1) << i;
            rises = (rises & ~bit) | (x < y ? bit : 0);
            falls = (falls & ~bit) | (x > y ? bit : 0);
        }

        void clear(int l, int r) {
            uint64_t keep = ~mask(l, r);
            rises &= keep;
            falls &= keep;
        }
    };

    struct Node {
        Shape shape;
        // Only the stored values have to fit ll. The difference between them
        // and their previous representation is kept modulo 2^64.
        ull shift;
    };

    int n = 0, blocks = 0;
    std::vector<ll> values;
    std::vector<Steps> steps;
    std::vector<Node> tree;

    static int first(int b) { return b * block_size; }
    static int block_end(int b) { return first(b) + (block_size - 1); }
    int last(int b) const { return std::min(n - 1, block_end(b)); }
    static size_t right_child(size_t p, int l, int mid) { return p + 2 * size_t(mid - l + 1); }

    static Shape join(const Shape& a, const Shape& b) {
        unsigned order = a.order & b.order;
        if (a.last < b.first) order &= nondecreasing;
        if (a.last > b.first) order &= nonincreasing;
        return {a.first, b.last, order ? a.runs + b.runs - (a.last == b.first) : 0, order};
    }

    static Shape constant(ll v) { return {v, v, 1, constant_order}; }

    static ll shifted(ll v, ull shift) { return from_bits(ull(v) + shift); }

    static Shape shifted(Shape s, ull shift) {
        s.first = shifted(s.first, shift);
        s.last = shifted(s.last, shift);
        return s;
    }

    // Uniform additions preserve the signs of the adjacent comparisons.
    Shape describe_block(int b, int l, int r) const {
        uint64_t mask = Steps::mask(l - first(b), r - first(b));
        uint64_t rises = steps[b].rises & mask, falls = steps[b].falls & mask;
        unsigned order = (rises ? 0 : nonincreasing) | (falls ? 0 : nondecreasing);
        int runs = order ? 1 + __builtin_popcountll(rises | falls) : 0;
        return {values[l], values[r], runs, order};
    }

    void pull(size_t p, size_t left, size_t right) {
        tree[p] = {join(tree[left].shape, tree[right].shape), 0};
    }

    void apply_set(size_t p, ll value) {
        tree[p] = {constant(value), 0};
    }

    void apply_add(size_t p, ull shift) {
        auto& node = tree[p];
        node.shape = shifted(node.shape, shift);
        node.shift += shift;
    }

    void build(size_t p, int l, int r) {
        if (l == r) {
            int a = first(l), b = last(r);
            Steps order;
            for (int i = b; i > a; --i) {
                order.rises = (order.rises << 1) | (values[i - 1] < values[i]);
                order.falls = (order.falls << 1) | (values[i - 1] > values[i]);
            }
            steps[l] = order;
            tree[p] = {describe_block(l, a, b), 0};
            return;
        }
        int mid = l + (r - l) / 2;
        size_t left = p + 1, right = right_child(p, l, mid);
        build(left, l, mid);
        build(right, mid + 1, r);
        pull(p, left, right);
    }

    template<bool Assign, bool Point = false>
    void modify(size_t p, int l, int r, int ql, int qr, ll value) {
        auto& node = tree[p];
        int a = first(l), b = last(r);
        if (Point ? a == b : (ql <= a && b <= qr)) {
            if constexpr (Assign) apply_set(p, value);
            else apply_add(p, ull(value));
            return;
        }
        if (l == r) {
            if (node.shape.constant()) {
                std::fill(values.begin() + a, values.begin() + b + 1, node.shape.first);
                steps[l] = {};
            } else if (node.shift) {
                for (int i = a; i <= b; ++i) values[i] = shifted(values[i], node.shift);
            }
            int start = Point ? ql : std::max(ql, a), end = Point ? ql : std::min(qr, b);
            if constexpr (Point) {
                if constexpr (Assign) values[start] = value;
                else values[start] += value;
            } else if constexpr (Assign) {
                std::fill(values.begin() + start, values.begin() + end + 1, value);
                steps[l].clear(start - a, end - a);
            } else {
                for (int i = start; i <= end; ++i) values[i] += value;
            }
            if (start > a) steps[l].set(start - a - 1, values[start - 1], values[start]);
            if (end < b) steps[l].set(end - a, values[end], values[end + 1]);
            node = {describe_block(l, a, b), 0};
            return;
        }

        int mid = l + (r - l) / 2, split = block_end(mid);
        size_t left = p + 1, right = right_child(p, l, mid);
        if (node.shape.constant()) {
            apply_set(left, node.shape.first);
            apply_set(right, node.shape.first);
        } else if (node.shift) {
            apply_add(left, node.shift);
            apply_add(right, node.shift);
        }
        if (ql <= split) modify<Assign, Point>(left, l, mid, ql, qr, value);
        if (Point ? ql > split : qr > split) modify<Assign, Point>(right, mid + 1, r, ql, qr, value);
        pull(p, left, right);
    }

    Shape describe(size_t p, int l, int r, int ql, int qr, ull shift) const {
        const auto& node = tree[p];
        int a = first(l), b = last(r);
        if (ql <= a && b <= qr) return node.shape.order ? shifted(node.shape, shift) : node.shape;
        if (node.shape.constant()) {
            return constant(shifted(node.shape.first, shift));
        }
        shift += node.shift;
        if (l == r) return shifted(describe_block(l, std::max(ql, a), std::min(qr, b)), shift);
        int mid = l + (r - l) / 2, split = block_end(mid);
        size_t left = p + 1, right = right_child(p, l, mid);
        if (qr <= split) return describe(left, l, mid, ql, qr, shift);
        if (ql > split) return describe(right, mid + 1, r, ql, qr, shift);
        Shape prefix = describe(left, l, mid, ql, qr, shift);
        if (!prefix.order) return prefix;
        return join(prefix, describe(right, mid + 1, r, ql, qr, shift));
    }

    template<bool Reverse, bool Shifted, bool Increasing>
    void scan_block(int base, int l, int r, uint64_t changes, uint64_t mask,
                    ull shift, lis_detail::PatienceTails& tails) const {
        size_t next = 0;
        auto push = [&](int i) {
            ll x = Shifted ? shifted(values[i], shift) : values[i];
            if constexpr (Increasing) tails.push_increasing(x, next);
            else tails.push(x);
        };
        int i = Reverse ? r : l;
        if (changes == mask) {
            for (int count = r - l + 1; count; --count) {
                push(i);
                i += Reverse ? -1 : 1;
            }
            return;
        }
        push(i);
        while (changes) {
            if constexpr (Reverse) {
                int j = 63 - __builtin_clzll(changes);
                push(base + j);
                changes ^= uint64_t(1) << j;
            } else {
                push(base + __builtin_ctzll(changes) + 1);
                changes &= changes - 1;
            }
        }
    }

    template<bool Reverse, bool Shifted = false>
    void append_block(int block, int l, int r, ull shift, lis_detail::PatienceTails& tails) const {
        int base = first(block);
        uint64_t mask = Steps::mask(l - base, r - base);
        uint64_t changes = (steps[block].rises | steps[block].falls) & mask;
        uint64_t opposite = Reverse ? steps[block].rises : steps[block].falls;
        if (r - l >= 15 && !(opposite & mask)) {
            scan_block<Reverse, Shifted, true>(base, l, r, changes, mask, shift, tails);
        } else {
            scan_block<Reverse, Shifted, false>(base, l, r, changes, mask, shift, tails);
        }
    }

    template<bool Reverse>
    void visit(size_t p, int l, int r, int ql, int qr, ull shift,
               lis_detail::PatienceTails& tails) const {
        const auto& node = tree[p];
        if (node.shape.constant()) {
            tails.push(shifted(node.shape.first, shift));
            return;
        }

        int a = first(l), b = last(r);
        if (ql <= a && b <= qr && (node.shape.order & (Reverse ? nondecreasing : nonincreasing))) {
            ll maximum = Reverse ? node.shape.last : node.shape.first;
            ll minimum = Reverse ? node.shape.first : node.shape.last;
            if (tails.try_nonincreasing(shifted(maximum, shift), shifted(minimum, shift))) return;
        }
        shift += node.shift;
        if (l == r) {
            a = std::max(a, ql);
            b = std::min(b, qr);
            if (shift) append_block<Reverse, true>(l, a, b, shift, tails);
            else append_block<Reverse>(l, a, b, 0, tails);
            return;
        }

        int mid = l + (r - l) / 2, split = block_end(mid);
        size_t left = p + 1, right = right_child(p, l, mid);
        if constexpr (Reverse) {
            if (qr > split) visit<Reverse>(right, mid + 1, r, ql, qr, shift, tails);
            if (ql <= split) visit<Reverse>(left, l, mid, ql, qr, shift, tails);
        } else {
            if (ql <= split) visit<Reverse>(left, l, mid, ql, qr, shift, tails);
            if (qr > split) visit<Reverse>(right, mid + 1, r, ql, qr, shift, tails);
        }
    }

    bool clip(int& l, int& r) const {
        l = std::max(l, 0);
        r = std::min(r, n - 1);
        return l <= r;
    }

    template<bool Reverse>
    static int monotone_lis(const Shape& shape) {
        constexpr unsigned decreasing = Reverse ? nondecreasing : nonincreasing;
        return (shape.order & decreasing) ? 1 : shape.runs;
    }

    template<bool Reverse>
    int block_lis(int start, int end, int block) const {
        constexpr unsigned decreasing = Reverse ? nondecreasing : nonincreasing;
        size_t p = 0;
        int l = 0, r = blocks - 1;
        while (l != r) {
            if (tree[p].shape.order & decreasing) return 1;
            int mid = l + (r - l) / 2;
            if (block <= mid) {
                ++p;
                r = mid;
            } else {
                p = right_child(p, l, mid);
                l = mid + 1;
            }
        }
        if (tree[p].shape.order & decreasing) return 1;
        if (int answer = monotone_lis<Reverse>(describe_block(block, start, end))) return answer;
        // Every pending shift applies to the whole block, so the raw values
        // have the same strict order as the current values.
        lis_detail::PatienceTails tails;
        append_block<Reverse>(block, start, end, 0, tails);
        return tails.size();
    }

    template<bool Reverse>
    int query(int l, int r) const {
        constexpr unsigned decreasing = Reverse ? nondecreasing : nonincreasing;
        const auto& whole = tree.front().shape;
        if (whole.order & decreasing) return 1;
        int len = r - l + 1;
        if (whole.runs == n) return len;
        if (l / block_size == r / block_size) return block_lis<Reverse>(l, r, l / block_size);
        if (len > block_size || whole.order) {
            if (int answer = monotone_lis<Reverse>(describe(0, 0, blocks - 1, l, r, 0))) return answer;
        }
        lis_detail::PatienceTails tails;
        visit<Reverse>(0, 0, blocks - 1, l, r, 0, tails);
        return tails.size();
    }

    void rebuild() {
        blocks = n ? (n - 1) / block_size + 1 : 0;
        steps.resize(blocks);
        tree.resize(blocks ? size_t(blocks) * 2 - 1 : 0);
        if (blocks) build(0, 0, blocks - 1);
    }

public:
    DynamicRangeLIS() = default;
    explicit DynamicRangeLIS(const std::vector<ll>& a) { init(a); }

    void init(const std::vector<ll>& a) {
        n = index_size(a.size());
        values = a;
        rebuild();
    }

    void init(std::vector<ll>&& a) {
        n = index_size(a.size());
        values = std::move(a);
        rebuild();
    }

    void set(int p, ll value) {
        if (p >= 0 && p < n) modify<true, true>(0, 0, blocks - 1, p, p, value);
    }

    void add(int p, ll value) {
        if (value && p >= 0 && p < n) modify<false, true>(0, 0, blocks - 1, p, p, value);
    }
    void set(int l, int r, ll value) { assign(l, r, value); }

    void assign(int l, int r, ll value) {
        if (clip(l, r)) modify<true>(0, 0, blocks - 1, l, r, value);
    }

    void add(int l, int r, ll value) {
        if (value && clip(l, r)) modify<false>(0, 0, blocks - 1, l, r, value);
    }

    // For HLD, carry one patience state through all directed intervals.
    void append(int l, int r, bool reverse, lis_detail::PatienceTails& tails) const {
        if (!clip(l, r)) return;
        if (reverse) visit<true>(0, 0, blocks - 1, l, r, 0, tails);
        else visit<false>(0, 0, blocks - 1, l, r, 0, tails);
    }

    int range_lis(int l, int r, bool reverse = false) const {
        if (!clip(l, r)) return 0;
        if (l == r) return 1;
        return reverse ? query<true>(l, r) : query<false>(l, r);
    }
};

}  // namespace nq
