#pragma once

#include "tree_path.hpp"

template<class Backend, bool OnEdges = false>
struct NqTreeOrder {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;

    NqTreeOrder() = default;
    NqTreeOrder(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        data.init(path.build(values, edges, root));
    }

    void set(int u, ll value) { data.set(path.item_index(u), value); }
    void add(int u, ll delta) { data.add(path.item_index(u), delta); }
    void set(int u, int v, ll value) {
        nq::path_set(data, path.segments(u, v), value);
    }
    void add(int u, int v, ll delta) {
        nq::path_add(data, path.segments(u, v), delta);
    }

    int count_le(int u, int v, ll x) const {
        int result = 0;
        path.for_each_interval(u, v, [&](int l, int r) {
            result += data.count_le(l, r, x);
            return true;
        });
        return result;
    }
    int count_lt(int u, int v, ll x) const {
        int result = 0;
        path.for_each_interval(u, v, [&](int l, int r) {
            result += data.count_lt(l, r, x);
            return true;
        });
        return result;
    }
    int count_between(int u, int v, ll lo, ll hi) const {
        if (lo > hi) return 0;
        int result = 0;
        path.for_each_interval(u, v, [&](int l, int r) {
            result += data.count_between(l, r, lo, hi);
            return true;
        });
        return result;
    }

    ll kth_smallest(int u, int v, int k) const { return select(path.segments(u, v), k); }
    ll kth_largest(int u, int v, int k) const {
        auto parts = path.segments(u, v);
        int len = parts.length();
        return k >= 1 && k <= len ? select(parts, len - k + 1) : 0;
    }
    ll median(int u, int v) const {
        auto parts = path.segments(u, v);
        int len = parts.length();
        return select(parts, len / 2 + len % 2);
    }

private:
    Path path;
    Backend data;

    ll select(const NqTreePath::Segments& parts, int k) const {
        if (parts.count == 0 || k <= 0) return 0;
        if (parts.count == 1) return data.kth_smallest(parts.data[0].l, parts.data[0].r, k);
        return data.kth_smallest(parts.intervals(), k);
    }
};
