#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

struct NqTreePath {
    using ll = long long;
    using Edges = std::vector<std::pair<int, int>>;

    struct Segment {
        int l, r;
        bool reverse;
    };
    struct Segments {
        // A root-to-leaf path crosses at most floor(log2(n)) light edges.
        static constexpr int capacity = 2 * std::numeric_limits<int>::digits + 1;
        std::array<Segment, capacity> data;
        int count = 0;

        Segments() = default;
        Segments(const Segments& other) noexcept : count(other.count) {
            std::copy_n(other.data.data(), count, data.data());
        }
        Segments& operator=(const Segments& other) noexcept {
            if (this != &other) {
                count = other.count;
                std::copy_n(other.data.data(), count, data.data());
            }
            return *this;
        }

        const Segment* begin() const { return data.data(); }
        const Segment* end() const { return data.data() + count; }

        struct IntervalView {
            struct Iterator {
                const Segment* part;
                std::pair<int, int> operator*() const { return {part->l, part->r}; }
                Iterator& operator++() { ++part; return *this; }
                bool operator!=(const Iterator& other) const { return part != other.part; }
            };
            const Segment* first;
            const Segment* last;
            Iterator begin() const { return {first}; }
            Iterator end() const { return {last}; }
        };

        IntervalView intervals() const { return {begin(), end()}; }

        int length() const {
            int len = 0;
            for (auto part : *this) len += part.r - part.l + 1;
            return len;
        }
    };

    struct Euler {
        std::vector<int> nodes, enter, exit;
    };

    NqTreePath() = default;
    NqTreePath(int n, const Edges& edges, int root = 1) { init(n, edges, root); }
    NqTreePath(const std::vector<ll>& values, const Edges& edges, int root = 1) {
        init(size_of(values), edges, root);
    }

    static int size_of(const std::vector<ll>& values) {
        if (values.size() > size_t(std::numeric_limits<int>::max())) {
            throw std::length_error("too many vertices");
        }
        return values.empty() ? 0 : int(values.size() - 1);
    }

    template<class Edge = std::pair<int, int>>
    void init(int size, const std::vector<Edge>& edges, int root = 1) {
        if (size < 0 || size == std::numeric_limits<int>::max()) {
            throw std::length_error("invalid vertex count");
        }
        n = size;
        if (edges.size() != size_t(n ? n - 1 : 0) || (n && !valid(root))) {
            throw std::invalid_argument("expected a tree on vertices 1..n");
        }
        parent.assign(size_t(n) + 1, -1);
        depth.assign(size_t(n) + 1, 0);
        head.assign(size_t(n) + 1, 1);
        position.assign(size_t(n) + 1, 0);
        if (!n) return;

        // The two directed entries per edge fit in uint32_t for int vertices.
        std::vector<uint32_t> offsets(size_t(n) + 2);
        for (const auto& edge : edges) {
            int u = std::get<0>(edge), v = std::get<1>(edge);
            if (!valid(u) || !valid(v)) throw std::invalid_argument("invalid tree edge");
            ++offsets[u + 1];
            ++offsets[v + 1];
        }
        for (size_t i = 1; i < offsets.size(); ++i) offsets[i] += offsets[i - 1];

        std::vector<int> adj(offsets.back());
        for (const auto& edge : edges) {
            int u = std::get<0>(edge), v = std::get<1>(edge);
            adj[offsets[u]++] = v;
            adj[offsets[v]++] = u;
        }
        for (size_t i = offsets.size() - 1; i > 0; --i) offsets[i] = offsets[i - 1];

        std::vector<int> order;
        order.reserve(n);
        order.push_back(root);
        parent[root] = 0;
        for (size_t i = 0; i < order.size(); ++i) {
            int u = order[i];
            for (size_t j = offsets[u]; j < offsets[u + 1]; ++j) {
                int v = adj[j];
                if (parent[v] != -1) continue;
                parent[v] = u;
                depth[v] = depth[u] + 1;
                order.push_back(v);
            }
        }
        if (order.size() != size_t(n)) throw std::invalid_argument("tree is disconnected");

        // 先用 head 记子树大小，position 记重儿子，再写入剖分结果。
        head[0] = 0;
        for (int i = n - 1; i > 0; --i) {
            int u = order[i], p = parent[u];
            head[p] += head[u];
            if (head[u] > head[position[p]]) position[p] = u;
        }

        int next = 0;
        order.clear();
        order.push_back(root);
        while (!order.empty()) {
            int top = order.back();
            order.pop_back();
            for (int u = top; u;) {
                int heavy = position[u];
                head[u] = top;
                position[u] = next++;
                for (size_t j = offsets[u]; j < offsets[u + 1]; ++j) {
                    int v = adj[j];
                    if (parent[v] == u && v != heavy) order.push_back(v);
                }
                u = heavy;
            }
        }
    }

    bool valid(int u) const { return u >= 1 && u <= n; }
    int size() const { return n; }
    int index(int u) const { return valid(u) ? position[u] : -1; }
    int parent_of(int u) const { return parent[u]; }

    int lca(int u, int v) const {
        if (!valid(u) || !valid(v)) return 0;
        while (head[u] != head[v]) {
            if (depth[head[u]] < depth[head[v]]) std::swap(u, v);
            u = parent[head[u]];
        }
        return depth[u] < depth[v] ? u : v;
    }

    int length(int u, int v) const {
        int w = lca(u, v);
        return w ? (depth[u] - depth[w]) + (depth[v] - depth[w]) + 1 : 0;
    }

    template<bool OnEdges = false>
    Segments segments(int u, int v) const {
        Segments result;
        if (!valid(u) || !valid(v)) return result;
        int tail = Segments::capacity;
        while (head[u] != head[v]) {
            if (depth[head[u]] >= depth[head[v]]) {
                result.data[result.count++] = {position[head[u]] - OnEdges, position[u] - OnEdges, true};
                u = parent[head[u]];
            } else {
                result.data[--tail] = {position[head[v]] - OnEdges, position[v] - OnEdges, false};
                v = parent[head[v]];
            }
        }
        int a = position[u], b = position[v];
        // Only this last chain contains the LCA. Its parent edge is off-path.
        if (!OnEdges || a != b) {
            result.data[result.count++] = {std::min(a, b), std::max(a, b) - OnEdges, a > b};
        }
        if (result.count != tail) {
            std::copy(result.data.begin() + tail, result.data.end(),
                      result.data.begin() + result.count);
        }
        result.count += Segments::capacity - tail;
        return result;
    }

    // 用于与方向无关的操作。回调返回 false 时提前结束。
    template<bool OnEdges = false, class F>
    bool for_each_interval(int u, int v, F&& f) const {
        if (!valid(u) || !valid(v)) return true;
        while (head[u] != head[v]) {
            if (depth[head[u]] < depth[head[v]]) std::swap(u, v);
            int top = head[u];
            if (!f(position[top] - OnEdges, position[u] - OnEdges)) return false;
            u = parent[top];
        }
        int l = position[u], r = position[v];
        if (l > r) std::swap(l, r);
        return (OnEdges && l == r) || f(l, r - OnEdges);
    }

    std::vector<ll> flatten(const std::vector<ll>& values) const {
        if (size_of(values) != n) throw std::invalid_argument("invalid vertex value count");
        std::vector<ll> result(n);
        for (int u = 1; u <= n; ++u) result[position[u]] = values[u];
        return result;
    }

    Euler euler() const {
        if (n > std::numeric_limits<int>::max() / 2) {
            throw std::length_error("doubled Euler tour does not fit in int");
        }
        Euler result;
        result.enter.resize(size_t(n) + 1);
        result.exit.resize(size_t(n) + 1);
        result.nodes.reserve(size_t(n) * 2);
        std::vector<int> preorder(n);
        for (int u = 1; u <= n; ++u) preorder[position[u]] = u;
        int last = 0;
        auto leave = [&] {
            result.exit[last] = int(result.nodes.size());
            result.nodes.push_back(last);
            last = parent[last];
        };
        for (int u : preorder) {
            while (last != parent[u]) leave();
            result.enter[u] = int(result.nodes.size());
            result.nodes.push_back(u);
            last = u;
        }
        while (last) leave();
        return result;
    }

private:
    int n = 0;
    std::vector<int> parent, depth, head, position;
};

using NqWeightedEdges = std::vector<std::tuple<int, int, long long>>;

template<bool OnEdges, bool KeepEdgeIds = true>
struct NqTreeValuePath : NqTreePath {
    using Input = std::conditional_t<OnEdges, int, const std::vector<ll>&>;
    using Edges = std::conditional_t<OnEdges, NqWeightedEdges, NqTreePath::Edges>;

    std::vector<ll> build(Input input, const Edges& edges, int root = 1) {
        if constexpr (OnEdges) {
            NqTreePath::init(input, edges, root);
            std::vector<ll> flat(value_count());
            if constexpr (KeepEdgeIds) edge_child.resize(edges.size());
            for (size_t i = 0; i < edges.size(); ++i) {
                auto [u, v, w] = edges[i];
                int child = parent_of(u) == v ? u : v;
                flat[value_index(child)] = w;
                if constexpr (KeepEdgeIds) edge_child[i] = child;
            }
            return flat;
        } else {
            NqTreePath::init(size_of(input), edges, root);
            return flatten(input);
        }
    }

    int value_count() const {
        return OnEdges && size() ? size() - 1 : size();
    }

    int value_index(int vertex) const {
        int p = index(vertex);
        return p < 0 ? -1 : p - OnEdges;
    }

    int item_vertex(int id) const {
        if constexpr (!OnEdges) return valid(id) ? id : 0;
        if (id <= 0 || size_t(id) > edge_child.size()) return 0;
        return edge_child[id - 1];
    }

    int item_index(int id) const { return value_index(item_vertex(id)); }

    Segments segments(int u, int v) const { return NqTreePath::segments<OnEdges>(u, v); }

    template<class F>
    bool for_each_interval(int u, int v, F&& f) const {
        return NqTreePath::for_each_interval<OnEdges>(u, v, std::forward<F>(f));
    }

    int length(int u, int v) const {
        int count = NqTreePath::length(u, v);
        return OnEdges && count ? count - 1 : count;
    }

private:
    std::vector<int> edge_child;
};

namespace nq {

template<class Backend>
auto path_set_impl(Backend& data, const NqTreePath::Segments& parts, long long value, int)
    -> decltype(data.set(parts.intervals(), value), void()) {
    data.set(parts.intervals(), value);
}

template<class Backend>
void path_set_impl(Backend& data, const NqTreePath::Segments& parts, long long value, ...) {
    for (auto part : parts) data.set(part.l, part.r, value);
}

template<class Backend>
auto path_add_impl(Backend& data, const NqTreePath::Segments& parts, long long value, int)
    -> decltype(data.add(parts.intervals(), value), void()) {
    data.add(parts.intervals(), value);
}

template<class Backend>
void path_add_impl(Backend& data, const NqTreePath::Segments& parts, long long value, ...) {
    for (auto part : parts) data.add(part.l, part.r, value);
}

template<class Backend>
void path_set(Backend& data, const NqTreePath::Segments& parts, long long value) {
    path_set_impl(data, parts, value, 0);
}

template<class Backend>
void path_add(Backend& data, const NqTreePath::Segments& parts, long long value) {
    path_add_impl(data, parts, value, 0);
}

}  // namespace nq
