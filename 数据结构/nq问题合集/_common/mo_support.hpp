#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "numeric.hpp"

namespace nq {

struct MoQuery {
    int l, r, time, id, extra = 0;
};

inline std::vector<int> mo_order(int n, const std::vector<MoQuery>& queries, int updates) {
    if (queries.empty()) return {};
    double q = double(queries.size()), len = std::max(1, n);
    double size = len / std::sqrt(q);
    if (updates) size = std::max(size, std::cbrt(len * len * updates / q));
    int block = int(std::max(1.0, std::min(len, size)));
    struct Key { uint64_t spatial; uint32_t time; int index; };
    std::vector<Key> keys;
    keys.reserve(queries.size());
    for (int i = 0; i < int(queries.size()); ++i) {
        const auto& x = queries[i];
        if (x.l > x.r) continue;
        uint32_t l = x.l / block, r = updates ? x.r / block : x.r;
        uint32_t rt = (l & 1) ? ~r : r;
        uint32_t t = ((l ^ r) & 1) ? ~uint32_t(x.time) : uint32_t(x.time);
        keys.push_back({(uint64_t(l) << 32) | rt, t, i});
    }
    std::sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) {
        if (a.spatial != b.spatial) return a.spatial < b.spatial;
        return a.time < b.time;
    });
    std::vector<int> order;
    order.reserve(keys.size());
    for (const auto& key : keys) order.push_back(key.index);
    return order;
}

inline bool separated(int l, int r, const MoQuery& next) {
    return next.l > r + 1 || next.r < l - 1;
}

template<class MoveLeft, class MoveRight, class Apply, class Answer>
void walk_mo(const std::vector<int>& order, const std::vector<MoQuery>& queries,
             MoveLeft left, MoveRight right, Apply apply, Answer answer) {
    if (order.empty()) return;
    int l = queries[order.front()].l, r = l - 1, t = 0;
    for (int i : order) {
        const auto& q = queries[i];
        if (separated(l, r, q)) {
            while (l <= r) left(l++, -1);
            l = q.l;
            r = l - 1;
        } else {
            while (l < q.l) left(l++, -1);
            while (r > q.r) right(r--, -1);
        }
        // Only the intersection needs to be maintained across time changes.
        while (t < q.time) apply(t++, l, r);
        while (t > q.time) apply(--t, l, r);
        while (l > q.l) left(--l, 1);
        while (r < q.r) right(++r, 1);
        answer(q);
    }
}

template<class MoveLeft, class MoveRight, class Apply, class Answer>
void run_mo(int n, const std::vector<MoQuery>& queries, int updates,
            MoveLeft left, MoveRight right, Apply apply, Answer answer) {
    walk_mo(mo_order(n, queries, updates), queries, left, right, apply, answer);
}

inline int add_mo_query(std::vector<MoQuery>& qs, int n, int l, int r, int time = 0) {
    int id = index_size(qs.size());
    qs.push_back({std::max(l, 0), std::min(r, n - 1), time, id});
    return id;
}

inline std::vector<ll> unique_values(std::vector<ll> values) {
    if (!std::is_sorted(values.begin(), values.end())) {
        if (std::is_sorted(values.rbegin(), values.rend())) std::reverse(values.begin(), values.end());
        else std::sort(values.begin(), values.end());
    }
    values.erase(std::unique(values.begin(), values.end()), values.end());
    index_size(values.size());
    return values;
}

inline int value_rank(const std::vector<ll>& values, ll value) {
    return int(std::lower_bound(values.begin(), values.end(), value) - values.begin());
}

struct ModeCounter {
    explicit ModeCounter(int values) {
        size_t total = 0;
        for (size_t len = std::max(1, values); len > 1; len = (len + 3) >> 2) {
            levels.push_back(total);
            total += (len + 3) & ~size_t(3);
        }
        levels.push_back(total);
        tree.resize(total + 1);
    }

    void adjust(int id, int delta) {
        size_t p = id;
        int count = int(tree[p] >> 32) + delta;
        tree[p] = count ? score(id, count) : 0;
        for (size_t d = 1; d < levels.size(); ++d) {
            const auto* child = tree.data() + levels[d - 1] + (p & ~size_t(3));
            uint64_t next = std::max(std::max(child[0], child[1]), std::max(child[2], child[3]));
            p >>= 2;
            uint64_t& parent = tree[levels[d] + p];
            if (parent == next) break;
            parent = next;
        }
    }
    int mode() const { return mode_with_extra(-1); }

    int mode_with_extra(int extra) const {
        uint64_t best = tree.back();
        if (extra >= 0) best = std::max(best, score(extra, int(tree[extra] >> 32) + 1));
        return best ? int(uint32_t(best) ^ order_mask) : -1;
    }

private:
    static constexpr uint32_t order_mask = std::numeric_limits<uint32_t>::max();
    static uint64_t score(int id, int count) {
        return (uint64_t(count) << 32) | (uint32_t(id) ^ order_mask);
    }
    std::vector<size_t> levels;
    std::vector<uint64_t> tree;
};

struct MexCounter {
    explicit MexCounter(int limit) : count(size_t(limit) + 1) {
        size_t bits = count.size();
        for (;;) {
            size_t words = (bits + 63) / 64;
            missing.emplace_back(words, ~uint64_t(0));
            if (bits % 64) missing.back().back() = (uint64_t(1) << (bits % 64)) - 1;
            if (words == 1) break;
            bits = words;
        }
    }

    void adjust(int x, int delta) {
        if (x < 0 || size_t(x) >= count.size()) return;
        int before = count[x];
        count[x] += delta;
        if ((before == 0) == (count[x] == 0)) return;
        bool set = count[x] == 0;
        size_t bit = x;
        for (auto& level : missing) {
            uint64_t mask = uint64_t(1) << (bit & 63);
            size_t word = bit >> 6;
            bool empty = level[word] == 0;
            if (set) level[word] |= mask;
            else level[word] &= ~mask;
            if (empty == (level[word] == 0)) break;
            set = level[word] != 0;
            bit = word;
        }
    }
    int mex() const {
        if (missing.back()[0] == 0) return int(count.size());
        size_t word = 0;
        for (auto it = missing.rbegin(); it != missing.rend(); ++it) {
            word = word * 64 + __builtin_ctzll((*it)[word]);
        }
        return int(word);
    }

private:
    std::vector<int> count;
    std::vector<std::vector<uint64_t>> missing;
};

struct ActiveFrequencies {
    explicit ActiveFrequencies(int values) : count(values), position(values) {}
    void adjust(int id, int delta) {
        int before = count[id];
        count[id] += delta;
        if (!before && count[id]) {
            position[id] = int(active.size());
            active.push_back(id);
        } else if (before && !count[id]) {
            int last = active.back(), pos = position[id];
            active[pos] = last;
            position[last] = pos;
            active.pop_back();
        }
    }

    template<class Table>
    void write(const std::vector<ll>& values, Table& table) const {
        write_with_extra(values, table, -1);
    }

    template<class Table>
    void write_with_extra(const std::vector<ll>& values, Table& table, int extra) const {
        table.reserve(active.size() + (extra >= 0 && !count[extra]));
        for (int id : active) table.emplace(values[id], count[id]);
        if (extra >= 0) ++table[values[extra]];
    }

private:
    std::vector<int> count, position, active;
};

}  // namespace nq
