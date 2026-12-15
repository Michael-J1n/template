#pragma once

#include <unordered_map>
#include "frequency_counter.hpp"
#include "point_mex_online.cpp"
#include "tree_path.hpp"

template<class Backend, bool OnEdges = false>
struct NqTreeFrequency {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;
    using Table = std::unordered_map<ll, int, nq::Hash64>;

    NqTreeFrequency() = default;
    NqTreeFrequency(Input values, const Edges& edges, int root = 1) {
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

    int count_eq(int u, int v, ll x) const {
        int result = 0;
        path.for_each_interval(u, v, [&](int l, int r) {
            result += data.count_eq(l, r, x);
            return true;
        });
        return result;
    }

    Table freq(int u, int v) const {
        auto parts = path.segments(u, v);
        if (parts.count == 1) return data.freq(parts.data[0].l, parts.data[0].r);
        Table result;
        for (auto part : parts) {
            visit(part.l, part.r, [&](ll x, int c) { result[x] += c; });
        }
        return result;
    }

    int distinct(int u, int v) const {
        auto parts = path.segments(u, v);
        if (parts.count == 1) return data.distinct(parts.data[0].l, parts.data[0].r);
        work.clear();
        auto report = [&](ll x) { work.add(x); };
        for (auto part : parts) visit_distinct(data, part.l, part.r, report, 0);
        return work.size();
    }

    std::pair<ll, int> mode_pair(int u, int v) const {
        auto parts = path.segments(u, v);
        if (parts.count == 1) return data.mode_pair(parts.data[0].l, parts.data[0].r);
        work.clear();
        std::pair<ll, int> best{};
        for (auto part : parts) {
            visit(part.l, part.r, [&](ll x, int count) {
                int c = work.add(x, count);
                if (c > best.second || (c == best.second && x < best.first)) best = {x, c};
            });
        }
        return best;
    }
    ll mode(int u, int v) const { return mode_pair(u, v).first; }

    int mex(int u, int v) const {
        auto parts = path.segments(u, v);
        if (parts.count == 1) return data.mex(parts.data[0].l, parts.data[0].r);
        return mex_parts(data, parts, 0);
    }

private:
    Path path;
    Backend data;
    mutable nq::FrequencyCounter work;
    mutable nq::MexScratch mex_work;

    template<class B, class Emit>
    static auto visit_counts(const B& b, int l, int r, Emit&& emit, int)
        -> decltype(b.visit_frequency_parts(l, r, emit), void()) {
        b.visit_frequency_parts(l, r, emit);
    }
    template<class B, class Emit>
    static void visit_counts(const B& b, int l, int r, Emit&& emit, long) {
        b.visit_frequencies(l, r, emit);
    }

    template<class Emit>
    void visit(int l, int r, Emit&& emit) const { visit_counts(data, l, r, emit, 0); }

    template<class B, class Emit>
    static auto visit_distinct(const B& b, int l, int r, Emit&& emit, int)
        -> decltype(b.visit_distinct_values(l, r, emit), void()) {
        b.visit_distinct_values(l, r, emit);
    }
    template<class B, class Emit>
    static void visit_distinct(const B& b, int l, int r, Emit&& emit, long) {
        visit_counts(b, l, r, [&](ll x, int) { emit(x); }, 0);
    }

    template<class B>
    auto mex_parts(const B& b, const NqTreePath::Segments& parts, int) const
        -> decltype(b.mex(parts.intervals())) {
        return b.mex(parts.intervals());
    }
    template<class B>
    int mex_parts(const B& b, const NqTreePath::Segments& parts, long) const {
        mex_work.init(parts.length());
        for (auto part : parts) visit_counts(b, part.l, part.r, [&](ll x, int) { mex_work.add(x); }, 0);
        return mex_work.mex();
    }
};

template<bool OnEdges>
struct NqTreePointMexOnline {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;
    NqTreePointMexOnline() = default;
    NqTreePointMexOnline(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        data.init(path.build(values, edges, root));
    }

    void set(int u, ll value) { data.set(path.item_index(u), value); }
    void add(int u, ll delta) { data.add(path.item_index(u), delta); }

    int mex(int u, int v) const {
        auto parts = path.segments(u, v);
        if (!parts.count) return 0;
        if (parts.count == 1) return data.mex(parts.data[0].l, parts.data[0].r);
        int len = parts.length(), stop = std::min(64, 1 + len / (4 * parts.count));
        for (int x = 0; x < stop; ++x) {
            bool present = false;
            for (auto part : parts) {
                if (data.contains(part.l, part.r, x)) {
                    present = true;
                    break;
                }
            }
            if (!present) return x;
        }
        work.init(len);
        for (auto part : parts) for (int i = part.l; i <= part.r; ++i) work.add(data.at(i));
        return work.mex(stop);
    }

private:
    Path path;
    PointMexOnline data;
    mutable nq::MexScratch work;
};

using TreePointMexOnline = NqTreePointMexOnline<false>;
