#ifndef NQ_POINT_INVERSION_ONLINE_CPP
#define NQ_POINT_INVERSION_ONLINE_CPP

#include "inversion_count.hpp"

// Point edits take O(1). Exact online queries take O(len log(len+1)).
struct PointInversionOnline {
    using ll = long long;
    PointInversionOnline() = default;
    PointInversionOnline(const std::vector<ll>& nums) { init(nums); }

    void init(const std::vector<ll>& nums) {
        nq::index_size(nums.size());
        values = nums;
    }

    ll at(int p) const { return values[p]; }
    void set(int p, ll v) {
        if (p >= 0 && p < int(values.size())) values[p] = v;
    }
    void add(int p, ll delta) {
        if (p >= 0 && p < int(values.size())) values[p] += delta;
    }

    template<class Emit>
    void for_each_value(int l, int r, Emit emit) const {
        l = std::max(l, 0);
        r = std::min(r, int(values.size()) - 1);
        for (int p = l; p <= r; ++p) emit(values[p]);
    }

    ll inversion_count(int l, int r, bool reverse = false) const {
        l = std::max(l, 0);
        r = std::min(r, int(values.size()) - 1);
        if (l >= r) return 0;
        return work.solve_range(values.data() + l, values.data() + r + 1, reverse);
    }

private:
    std::vector<ll> values;
    mutable nq::InversionWorkspace<ll> work;
};

#endif
