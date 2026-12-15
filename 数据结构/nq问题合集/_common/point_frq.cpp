#ifndef NQ_POINT_FRQ_CPP
#define NQ_POINT_FRQ_CPP

#include "value_positions.hpp"

// One previous-position minimum per segment. Each reported leaf is the
// first occurrence of its value in the requested range.
struct PointRangeFrq {
    using ll = long long;
    using Hash = nq::Hash64;
    using Table = std::unordered_map<ll, int, Hash>;

    PointRangeFrq() = default;
    PointRangeFrq(const std::vector<ll>& nums) { init(nums); }

    void init(const std::vector<ll>& nums) {
        int n = nq::index_size(nums.size());
        base = 1;
        while (base < size_t(n)) base <<= 1;
        previous.assign(2 * base, {});
        next.assign(n, n);
        positions.init(nums, [&](int p, int prev) {
            previous[base + p] = {prev, prev};
            if (prev != -1) next[prev] = p;
        });
        for (size_t i = base - 1; i; --i) {
            previous[i] = merge(previous[2 * i], previous[2 * i + 1]);
        }
    }

    void set(int p, ll value) {
        if (p < 0 || p >= positions.size() || positions.at(p) == value) return;
        auto [old_value, new_value] = positions.set(p, value);
        if (old_value.prev != -1) {
            next[old_value.prev] = old_value.next == -1 ? positions.size() : old_value.next;
        }
        if (old_value.next != -1) update_previous(old_value.next, old_value.prev);
        if (new_value.prev != -1) next[new_value.prev] = p;
        next[p] = new_value.next == -1 ? positions.size() : new_value.next;
        update_previous(p, new_value.prev);
        if (new_value.next != -1) update_previous(new_value.next, p);
    }

    void add(int p, ll delta) {
        if (p >= 0 && p < positions.size() && delta) set(p, positions.at(p) + delta);
    }

    ll at(int p) const { return positions.at(p); }

    int count_eq(int l, int r, ll x) const {
        normalize(l, r);
        return l <= r ? positions.count_eq(l, r, x) : 0;
    }

    template<class Emit>
    void visit_frequencies(int l, int r, Emit emit) const {
        normalize(l, r);
        if (l > r) return;
        auto report = [&](int first) {
            ll value = at(first);
            emit(value, frequency_from(first, r, value));
            return true;
        };
        visit(1, 0, base, l, r, report);
    }

    template<class Emit>
    void visit_distinct_values(int l, int r, Emit emit) const {
        normalize(l, r);
        if (l > r) return;
        auto report = [&](int p) {
            emit(at(p));
            return true;
        };
        visit(1, 0, base, l, r, report);
    }

    // Aggregators can consume individual items when a slice is dense.
    template<class Emit>
    void visit_frequency_parts(int l, int r, Emit emit) const {
        normalize(l, r);
        if (l > r) return;
        std::vector<int> first;
        if (r - l >= 32 && collect_first(l, r, first)) {
            for (int p : first) {
                ll value = at(p);
                emit(value, frequency_from(p, r, value));
            }
        } else {
            for (int p = l; p <= r; ++p) emit(at(p), 1);
        }
    }

    Table freq(int l, int r) const {
        Table result;
        normalize(l, r);
        if (l > r) return result;
        int len = r - l + 1;
        first_positions.clear();
        if (len > 32 && collect_first(l, r, first_positions)) {
            result.reserve(first_positions.size());
            for (int p : first_positions) {
                ll value = at(p);
                result.emplace(value, frequency_from(p, r, value));
            }
        } else {
            // At least len/16 distinct keys were found, so scanning costs O(D).
            result.reserve(len);
            for (int i = l; i <= r; ++i) ++result[at(i)];
        }
        return result;
    }

    int distinct(int l, int r) const {
        normalize(l, r);
        if (l > r) return 0;
        if (!l && r == positions.size() - 1) return positions.distinct_values();
        return count_first(1, 0, base, l, r);
    }

    std::pair<ll, int> mode_pair(int l, int r) const {
        std::pair<ll, int> best{};
        visit_frequencies(l, r, [&](ll x, int c) {
            if (c > best.second || (c == best.second && x < best.first)) best = {x, c};
        });
        return best;
    }

    ll mode(int l, int r) const { return mode_pair(l, r).first; }

private:
    struct Bounds {
        int min = std::numeric_limits<int>::max();
        int max = std::numeric_limits<int>::min();
    };

    nq::ValuePositions<> positions;
    size_t base = 1;
    std::vector<Bounds> previous;
    std::vector<int> next;
    mutable std::vector<int> first_positions;

    static Bounds merge(Bounds a, Bounds b) {
        return {std::min(a.min, b.min), std::max(a.max, b.max)};
    }

    int frequency_from(int first, int r, ll value) const {
        int second = next[first];
        if (second > r) return 1;
        if (next[second] > r) return 2;
        return positions.count_eq(first, r, value);
    }

    bool collect_first(int l, int r, std::vector<int>& first) const {
        size_t limit = std::max(1, (r - l + 1) / 16);
        auto collect = [&](int p) {
            first.push_back(p);
            return first.size() < limit;
        };
        return visit(1, 0, base, l, r, collect);
    }

    void normalize(int& l, int& r) const {
        l = std::max(l, 0);
        r = std::min(r, positions.size() - 1);
    }
    void update_previous(int p, int prev) {
        size_t i = base + p;
        previous[i] = {prev, prev};
        while (i >>= 1) {
            auto cur = merge(previous[2 * i], previous[2 * i + 1]);
            if (previous[i].min == cur.min && previous[i].max == cur.max) break;
            previous[i] = cur;
        }
    }

    template<class Emit>
    bool visit(size_t node, size_t left, size_t right, int l, int r, Emit& emit) const {
        if (right <= size_t(l) || left > size_t(r) || previous[node].min >= l) return true;
        if (previous[node].max < l) {
            for (size_t p = std::max(left, size_t(l)), end = std::min(right, size_t(r) + 1); p < end; ++p) {
                if (!emit(int(p))) return false;
            }
            return true;
        }
        size_t mid = (left + right) / 2;
        return visit(2 * node, left, mid, l, r, emit) &&
               visit(2 * node + 1, mid, right, l, r, emit);
    }

    int count_first(size_t node, size_t left, size_t right, int l, int r) const {
        if (right <= size_t(l) || left > size_t(r) || previous[node].min >= l) return 0;
        if (previous[node].max < l) {
            return int(std::min(right, size_t(r) + 1) - std::max(left, size_t(l)));
        }
        size_t mid = (left + right) / 2;
        return count_first(2 * node, left, mid, l, r) + count_first(2 * node + 1, mid, right, l, r);
    }
};

#endif
