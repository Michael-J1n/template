#pragma once

#include <unordered_map>
#include "mo_support.hpp"
#include "tree_path.hpp"

// Odd multiplicity on the doubled Euler tour selects the path's child vertices.
// A point query may add the LCA. An edge query always excludes its incoming edge.
template<bool OnEdges, bool KeepUpdates = true>
struct NqTreePathMo {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges, KeepUpdates>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;
    using Table = std::unordered_map<ll, int, nq::Hash64>;

    NqTreePathMo() = default;
    NqTreePathMo(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        if constexpr (OnEdges) {
            auto flat = path.build(values, edges, root);
            initial.assign(size_t(path.size()) + 1, 0);
            for (int u = 1; u <= path.size(); ++u) {
                int p = path.value_index(u);
                if (p >= 0) initial[u] = flat[p];
            }
        } else {
            path.init(NqTreePath::size_of(values), edges, root);
            initial = values;
            if (initial.empty()) initial.push_back(0);
        }
        euler = path.euler();
        updates.clear();
        queries.clear();
    }

    template<bool Enabled = KeepUpdates, std::enable_if_t<Enabled, int> = 0>
    int add_update(int item, ll value) {
        int id = nq::index_size(updates.size());
        updates.push_back({path.item_vertex(item), value});
        return id;
    }

    int add_query(int u, int v) {
        int id = nq::index_size(queries.size()), time = int(updates.size());
        if (!path.valid(u) || !path.valid(v)) {
            queries.push_back({0, -1, time, id});
            return id;
        }
        if (euler.enter[u] > euler.enter[v]) std::swap(u, v);
        int lca = path.lca(u, v);
        // For edge queries every nonempty window starts after the root's
        // entrance and ends before its exit, including during Mo moves.
        if (lca == u) queries.push_back({euler.enter[u] + OnEdges, euler.enter[v], time, id});
        else queries.push_back({euler.exit[u], euler.enter[v], time, id, OnEdges ? 0 : lca});
        return id;
    }

    std::vector<int> solve_distinct() const {
        std::vector<int> result(queries.size());
        if (!has_query()) return result;
        auto values = compressed_values();
        std::vector<int> count(values.size());
        int distinct = 0;
        run([&](ll value) { return nq::value_rank(values, value); }, [&](int x, int delta) {
            bool had = count[x] != 0;
            count[x] += delta;
            distinct += int(count[x] != 0) - int(had);
        }, [&](int id, int extra) { result[id] = distinct + (extra >= 0 && count[extra] == 0); });
        return result;
    }

    std::vector<Table> solve_tables() const {
        std::vector<Table> result(queries.size());
        if (!has_query()) return result;
        auto values = compressed_values();
        nq::ActiveFrequencies frequency(int(values.size()));
        run([&](ll value) { return nq::value_rank(values, value); },
            [&](int x, int d) { frequency.adjust(x, d); },
            [&](int id, int extra) { frequency.write_with_extra(values, result[id], extra); });
        return result;
    }

    std::vector<ll> solve_mode() const {
        std::vector<ll> result(queries.size());
        if (!has_query()) return result;
        auto values = compressed_values();
        nq::ModeCounter mode(int(values.size()));
        run([&](ll value) { return nq::value_rank(values, value); },
            [&](int x, int d) { mode.adjust(x, d); },
            [&](int id, int extra) { result[id] = values[mode.mode_with_extra(extra)]; });
        return result;
    }

    std::vector<int> solve_mex() const {
        std::vector<int> result(queries.size());
        if (!has_query()) return result;
        nq::MexCounter missing(path.value_count());
        run([&](ll value) { return value >= 0 && value <= path.value_count() ? int(value) : -1; },
            [&](int x, int d) { missing.adjust(x, d); },
            [&](int id, int extra) {
                missing.adjust(extra, 1);
                result[id] = missing.mex();
                missing.adjust(extra, -1);
            });
        return result;
    }

private:
    Path path;
    NqTreePath::Euler euler;
    std::vector<ll> initial{0};
    std::vector<std::pair<int, ll>> updates;
    std::vector<nq::MoQuery> queries;

    bool has_query() const {
        return std::any_of(queries.begin(), queries.end(), [](const auto& q) { return q.l <= q.r; });
    }

    std::vector<ll> compressed_values() const {
        std::vector<ll> values;
        values.reserve(path.value_count());
        for (int u = 1; u <= path.size(); ++u) {
            if (!OnEdges || path.parent_of(u)) values.push_back(initial[u]);
        }
        for (auto [u, value] : updates) if (u) values.push_back(value);
        return nq::unique_values(std::move(values));
    }

    template<class Encode, class Adjust, class Answer>
    void run(Encode encode, Adjust adjust, Answer answer) const {
        if (queries.empty() || !path.size()) return;
        std::vector<int> a(initial.size()), mods(updates.size());
        for (int u = 1; u <= path.size(); ++u) {
            if (!OnEdges || path.parent_of(u)) a[u] = encode(initial[u]);
        }
        for (size_t i = 0; i < updates.size(); ++i) {
            if (updates[i].first) mods[i] = encode(updates[i].second);
        }
        std::vector<unsigned char> active(initial.size());
        auto toggle = [&](int u) {
            adjust(a[u], active[u] ? -1 : 1);
            active[u] ^= 1;
        };
        auto move = [&](int p, int) { toggle(euler.nodes[p]); };
        auto apply = [&](int id, int, int) {
            int u = updates[id].first;
            if (!u || a[u] == mods[id]) return;
            if (active[u]) adjust(a[u], -1);
            std::swap(a[u], mods[id]);
            if (active[u]) adjust(a[u], 1);
        };
        nq::run_mo(int(euler.nodes.size()), queries, int(updates.size()), move, move, apply,
                   [&](const nq::MoQuery& q) {
                       answer(q.id, q.extra ? a[q.extra] : -1);
                   });
    }
};

using TreePathMo = NqTreePathMo<false>;
