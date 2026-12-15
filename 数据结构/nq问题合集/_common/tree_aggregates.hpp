#pragma once

#include "tree_path.hpp"
#include "basic_range_node.hpp"
#include "max_subarray_node.hpp"

template<class Backend, bool OnEdges = false, bool KeepEdgeIds = true>
struct NqTreeBasic {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges, KeepEdgeIds>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;
    using Node = nq::BasicRangeNode;

    NqTreeBasic() = default;
    NqTreeBasic(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        data.init(path.build(values, edges, root));
    }

    void set(int u, ll value) { data.set(path.item_index(u), value); }
    void add(int u, ll delta) { data.add(path.item_index(u), delta); }
    void set(int u, int v, ll value) {
        path.for_each_interval(u, v, [&](int l, int r) {
            data.set(l, r, value);
            return true;
        });
    }
    void add(int u, int v, ll delta) {
        if (delta) path.for_each_interval(u, v, [&](int l, int r) {
            data.add(l, r, delta);
            return true;
        });
    }

    Node query(int u, int v) const {
        Node answer;
        path.for_each_interval(u, v, [&](int l, int r) {
            answer = nq::merge_basic_range(answer, data.query(l, r));
            return true;
        });
        return answer;
    }
    ll range_sum(int u, int v) const {
        nq::ull result = 0;
        path.for_each_interval(u, v, [&](int l, int r) {
            result += nq::ull(data.range_sum(l, r));
            return true;
        });
        return nq::from_bits(result);
    }
    ll range_max(int u, int v) const {
        ll result = Node::NEG;
        path.for_each_interval(u, v, [&](int l, int r) {
            result = std::max(result, data.range_max(l, r));
            return true;
        });
        return result;
    }
    ll range_min(int u, int v) const {
        ll result = Node::INF;
        path.for_each_interval(u, v, [&](int l, int r) {
            result = std::min(result, data.range_min(l, r));
            return true;
        });
        return result;
    }
    ll range_gcd(int u, int v) const {
        nq::ull result = 0;
        path.for_each_interval(u, v, [&](int l, int r) {
            result = nq::basic_gcd(result, nq::magnitude(data.range_gcd(l, r)));
            return result != 1;
        });
        return nq::from_bits(result);
    }

private:
    Path path;
    Backend data;
};

template<class Backend, bool OnEdges = false, bool KeepEdgeIds = true>
struct NqTreeMaxSubarray {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges, KeepEdgeIds>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;
    using Node = nq::MaxSubarrayNode;

    NqTreeMaxSubarray() = default;
    NqTreeMaxSubarray(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    template<class T = Backend, class = decltype(std::declval<T&>().init(std::declval<const std::vector<ll>&>(), 0))>
    NqTreeMaxSubarray(Input values, const Edges& edges, int root, int block_size) {
        init(values, edges, root, block_size);
    }
    template<class T = Backend, class = decltype(std::declval<T&>().init(std::declval<const std::vector<ll>&>(), 0))>
    void init(Input values, const Edges& edges, int root, int block_size) {
        data.init(path.build(values, edges, root), block_size);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        data.init(path.build(values, edges, root));
    }

    void set(int u, ll value) { data.set(path.item_index(u), value); }
    void add(int u, ll delta) { data.add(path.item_index(u), delta); }
    void set(int u, int v, ll value) {
        path.for_each_interval(u, v, [&](int l, int r) {
            data.set(l, r, value);
            return true;
        });
    }
    void add(int u, int v, ll delta) {
        if (delta) path.for_each_interval(u, v, [&](int l, int r) {
            data.add(l, r, delta);
            return true;
        });
    }

    Node query(int u, int v) const { return fold(path.segments(u, v)); }
    ll range_max_subarray(int u, int v) const {
        auto parts = path.segments(u, v);
        if (parts.count == 1) {
            const auto& part = *parts.begin();
            return data.range_max_subarray(part.l, part.r);
        }
        return fold(parts).best;
    }

private:
    Node fold(const typename Path::Segments& parts) const {
        Node answer;
        for (auto part : parts) {
            Node here = data.query(part.l, part.r);
            if (part.reverse) here = nq::reverse_max_subarray(here);
            answer = nq::merge_max_subarray(answer, here);
        }
        return answer;
    }

    Path path;
    Backend data;
};
