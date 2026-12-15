#ifndef NQ_POINT_MODE_MO_CPP
#define NQ_POINT_MODE_MO_CPP

#include "mo_support.hpp"

// Group point events by time and keep the smallest value at maximum frequency.
struct PointModeMo {
    using ll = long long;
    PointModeMo() = default;
    PointModeMo(const std::vector<ll>& a) { init(a); }

    void init(const std::vector<ll>& a) {
        nq::index_size(a.size());
        initial = a;
        updates.clear();
        queries.clear();
    }
    int add_update(int p, ll value) {
        int id = nq::index_size(updates.size());
        updates.push_back({p, value});
        return id;
    }
    int add_query(int l, int r) {
        return nq::add_mo_query(queries, int(initial.size()), l, r, int(updates.size()));
    }

    std::vector<ll> solve_mode() const {
        int n = int(initial.size());
        std::vector<ll> result(queries.size());
        if (!n || std::none_of(queries.begin(), queries.end(), [](const auto& q) { return q.l <= q.r; })) {
            return result;
        }
        std::vector<ll> all = initial;
        for (auto [p, value] : updates) if (p >= 0 && p < n) all.push_back(value);
        auto values = nq::unique_values(std::move(all));
        if (values.size() == 1) {
            for (const auto& q : queries) if (q.l <= q.r) result[q.id] = values[0];
            return result;
        }
        std::vector<int> a(n);
        for (int i = 0; i < n; ++i) a[i] = nq::value_rank(values, initial[i]);
        std::vector<int> mods(updates.size());
        for (size_t i = 0; i < mods.size(); ++i) {
            auto [p, value] = updates[i];
            if (p >= 0 && p < n) mods[i] = nq::value_rank(values, value);
        }

        nq::ModeCounter counter(int(values.size()));
        auto move = [&](int p, int delta) { counter.adjust(a[p], delta); };
        auto apply = [&](int id, int l, int r) {
            int p = updates[id].first;
            if (p < 0 || p >= n || a[p] == mods[id]) return;
            bool inside = l <= p && p <= r;
            if (inside) move(p, -1);
            std::swap(a[p], mods[id]);
            if (inside) move(p, 1);
        };
        nq::run_mo(n, queries, int(updates.size()), move, move, apply,
                   [&](const nq::MoQuery& q) { result[q.id] = values[counter.mode()]; });
        return result;
    }

private:
    std::vector<ll> initial;
    std::vector<std::pair<int, ll>> updates;
    std::vector<nq::MoQuery> queries;
};

#endif
