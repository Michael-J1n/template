#ifndef NQ_POINT_MEX_MO_CPP
#define NQ_POINT_MEX_MO_CPP

#include "mo_support.hpp"

// Keep only attainable mex values; use a hierarchy of missing-value bitsets.
struct PointMexMo {
    using ll = long long;
    PointMexMo() = default;
    PointMexMo(const std::vector<ll>& a) { init(a); }

    void init(const std::vector<ll>& a) {
        int n = nq::index_size(a.size());
        initial.resize(n);
        contains_zero = false;
        for (int i = 0; i < n; ++i) {
            initial[i] = normalize(a[i]);
            contains_zero |= initial[i] == 0;
        }
        updates.clear();
        queries.clear();
    }
    int add_update(int p, ll value) {
        int id = nq::index_size(updates.size());
        updates.push_back({p, normalize(value)});
        contains_zero |= value == 0 && p >= 0 && size_t(p) < initial.size();
        return id;
    }
    int add_query(int l, int r) {
        return nq::add_mo_query(queries, int(initial.size()), l, r, int(updates.size()));
    }

    std::vector<int> solve_mex() const {
        int n = int(initial.size());
        std::vector<int> result(queries.size());
        if (!contains_zero || queries.empty() || !n) return result;
        int limit = 0;
        for (const auto& q : queries) if (q.l <= q.r) limit = std::max(limit, q.r - q.l + 1);
        if (!limit) return result;
        auto a = initial;
        auto mods = updates;
        nq::MexCounter counter(limit);
        auto move = [&](int p, int delta) { counter.adjust(a[p], delta); };
        auto apply = [&](int id, int l, int r) {
            auto& [p, value] = mods[id];
            if (p < 0 || p >= n || a[p] == value) return;
            bool inside = l <= p && p <= r;
            if (inside) move(p, -1);
            std::swap(a[p], value);
            if (inside) move(p, 1);
        };
        nq::run_mo(n, queries, int(mods.size()), move, move, apply,
                   [&](const nq::MoQuery& q) { result[q.id] = counter.mex(); });
        return result;
    }

private:
    std::vector<int> initial;
    std::vector<std::pair<int, int>> updates;
    std::vector<nq::MoQuery> queries;
    bool contains_zero = false;

    int normalize(ll value) const {
        return value >= 0 && value <= ll(initial.size()) ? int(value) : -1;
    }
};

#endif
