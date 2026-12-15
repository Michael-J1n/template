#ifndef NQ_POINT_DISTINCT_CPP
#define NQ_POINT_DISTINCT_CPP

#include "point_order.cpp"
#include "value_positions.hpp"

// Maintain the predecessor of each occurrence and count predecessors below l.
struct PointDistinct {
    using ll = long long;
    PointDistinct() = default;
    PointDistinct(const std::vector<ll>& nums) { init(nums); }

    void init(const std::vector<ll>& nums) {
        std::vector<int> previous(nq::index_size(nums.size()), -1);
        positions.init(nums, [&](int p, int prev) { previous[p] = prev; });
        order.init(previous);
    }

    void set(int p, ll value) {
        if (p < 0 || p >= positions.size() || positions.at(p) == value) return;
        auto [old_value, new_value] = positions.set(p, value);
        if (old_value.next != -1) order.set(old_value.next, old_value.prev);
        order.set(p, new_value.prev);
        if (new_value.next != -1) order.set(new_value.next, p);
    }

    void add(int p, ll delta) {
        if (p >= 0 && p < positions.size() && delta) set(p, positions.at(p) + delta);
    }

    int distinct(int l, int r) const {
        l = std::max(l, 0);
        if (!l && r >= positions.size() - 1) return positions.distinct_values();
        return order.count_lt(l, r, l);
    }

private:
    nq::ValuePositions<> positions;
    BasicPointRangeOrder<int> order;
};

#endif
