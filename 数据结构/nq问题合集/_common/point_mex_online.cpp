#ifndef NQ_POINT_MEX_ONLINE_CPP
#define NQ_POINT_MEX_ONLINE_CPP

#include "value_positions.hpp"

namespace nq {
struct MexScratch {
    void init(int len) {
        limit = len;
        if (marks.size() <= size_t(len)) marks.resize(size_t(len) + 1);
        if (++epoch == 0) {
            std::fill(marks.begin(), marks.end(), 0);
            ++epoch;
        }
    }
    void add(ll v) {
        if (v >= 0 && v <= limit) marks[size_t(v)] = epoch;
    }
    int mex(int from = 0) const {
        while (from < limit && marks[from] == epoch) ++from;
        return from;
    }
private:
    std::vector<uint32_t> marks;
    uint32_t epoch = 0;
    int limit = 0;
};
}  // namespace nq

// Try small candidates via position treaps, then scan if the mex is large.
struct PointMexOnline {
    using ll = long long;
    PointMexOnline() = default;
    PointMexOnline(const std::vector<ll>& nums) { init(nums); }

    void init(const std::vector<ll>& nums) {
        positions.init(nums);
        std::vector<Bounds>().swap(first_bounds);
        scan_work = 0;
    }
    ll at(int p) const { return positions.at(p); }

    void set(int p, ll value) {
        if (p < 0 || p >= positions.size()) return;
        ll old = at(p);
        if (old == value) return;
        auto change = positions.set(p, value);
        if (first_bounds.empty()) return;
        if (track(old) && change.old_value.prev == -1) {
            change_first(old, change.old_value.next == -1 ? positions.size() : change.old_value.next);
        }
        if (track(value) && change.new_value.prev == -1) change_first(value, p);
    }
    void add(int p, ll delta) {
        if (p >= 0 && p < positions.size() && delta) {
            set(p, nq::from_bits(nq::ull(at(p)) + nq::ull(delta)));
        }
    }

    bool contains(int l, int r, ll x) const {
        l = std::max(l, 0);
        r = std::min(r, positions.size() - 1);
        return l <= r && positions.contains(l, r, x);
    }

    int mex(int l, int r) const {
        l = std::max(l, 0);
        r = std::min(r, positions.size() - 1);
        if (l > r) return 0;
        int len = r - l + 1, stop = std::min(64, 1 + len / 8);
        for (int x = 0; x < stop; ++x) if (!positions.contains(l, r, x)) return x;
        if (len >= std::max(512, positions.size() / 16)) {
            if (first_bounds.empty()) {
                scan_work += len;
                if (scan_work >= size_t(positions.size())) build_first();
            }
            if (!first_bounds.empty()) {
                int budget = 32;
                int answer = first_missing(1, 0, first_base, stop, len, l, r, budget);
                if (answer >= 0) return answer;
            }
        }
        scratch.init(len);
        for (int p = l; p <= r; ++p) scratch.add(at(p));
        return scratch.mex(stop);
    }

private:
    struct Bounds { int minimum, maximum; };
    nq::ValuePositions<true> positions;
    mutable nq::MexScratch scratch;
    mutable std::vector<Bounds> first_bounds;
    mutable size_t first_base = 1, scan_work = 0;

    bool track(ll value) const { return value >= 0 && value <= positions.size(); }

    void pull_first(size_t node) const {
        Bounds a = first_bounds[node * 2], b = first_bounds[node * 2 + 1];
        first_bounds[node] = {std::min(a.minimum, b.minimum), std::max(a.maximum, b.maximum)};
    }
    void build_first() const {
        int n = positions.size();
        first_base = 1;
        while (first_base < size_t(n) + 1) first_base <<= 1;
        first_bounds.assign(first_base * 2, {n, n});
        for (int p = n; p-- > 0;) {
            ll value = at(p);
            if (track(value)) first_bounds[first_base + size_t(value)] = {p, p};
        }
        for (size_t u = first_base; --u;) pull_first(u);
    }
    void change_first(ll value, int p) {
        size_t u = first_base + size_t(value);
        first_bounds[u] = {p, p};
        while (u >>= 1) pull_first(u);
    }
    int first_missing(size_t u, size_t lo, size_t hi, int from, int limit,
                      int l, int r, int& budget) const {
        if (hi <= size_t(from) || lo >= size_t(limit)) return limit;
        Bounds bounds = first_bounds[u];
        if (l <= bounds.minimum && bounds.maximum <= r) return limit;
        if (hi - lo == 1) {
            int value = int(lo);
            if (bounds.maximum > r) return value;
            // The first position can precede the query while another is inside it.
            if (budget-- == 0) return -1;
            return positions.contains(l, r, value) ? limit : value;
        }
        size_t mid = lo + (hi - lo) / 2;
        int left = first_missing(u * 2, lo, mid, from, limit, l, r, budget);
        return left != limit ? left : first_missing(u * 2 + 1, mid, hi, from, limit, l, r, budget);
    }
};

#endif
