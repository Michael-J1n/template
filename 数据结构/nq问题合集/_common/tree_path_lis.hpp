#pragma once

#include <algorithm>
#include <utility>
#include <vector>

#include "dynamic_range_lis.hpp"
#include "static_range_lis.hpp"
#include "tree_path.hpp"

namespace nq {

namespace lis_detail {

inline int path_lis(const DynamicRangeLIS& values, const NqTreePath::Segments& parts) {
    if (!parts.count) return 0;
    if (parts.count == 1) {
        auto part = *parts.begin();
        return values.range_lis(part.l, part.r, part.reverse);
    }
    PatienceTails tails;
    for (auto part : parts) values.append(part.l, part.r, part.reverse, tails);
    return tails.size();
}

}  // namespace lis_detail

// 节点编号 1..n，values[0] 忽略。按 u -> v 的顺序求严格 LIS 长度。
// 边权模式使用 (n, edges, root)，空路径返回 0。
// 建树最坏 O(n log^2 n)。长度小于 64 的重链直接扫描。
// 单条重链 O(log n)。多条重链最坏 O(h log n + k log(L+1))。
template<bool OnEdges>
class NqStaticTreePathLIS {
    static constexpr int min_index_length = 64;

    struct Chain {
        int first, last;
        StaticRangeLIS forward, reverse;
    };

    using Layout = NqTreeValuePath<OnEdges, false>;
    Layout hld;
    DynamicRangeLIS values;
    std::vector<Chain> indexed_chains;
    lis_detail::LisRankBits indexed_starts;

public:
    using Input = typename Layout::Input;
    using Edges = typename Layout::Edges;
    NqStaticTreePathLIS() = default;
    NqStaticTreePathLIS(Input input, const Edges& edges, int root = 1) {
        init(input, edges, root);
    }

    void init(Input input, const Edges& edges, int root = 1) {
        auto flat = hld.build(input, edges, root);
        int n = hld.value_count();
        indexed_chains.clear();
        indexed_starts = {};

        std::vector<char> starts(n);
        for (int u = 1; u <= hld.size(); ++u) {
            int pos = hld.value_index(u), parent = hld.parent_of(u);
            // A heavy child is placed immediately after its parent in HLD.
            if (pos > 0) starts[pos] = pos != hld.value_index(parent) + 1;
        }
        for (int l = 0; l < n;) {
            int r = l + 1;
            while (r < n && !starts[r]) ++r;
            if (r - l >= min_index_length) {
                Chain chain{l, r - 1, {}, {}};
                std::vector<ll> sequence(flat.begin() + l, flat.begin() + r);
                chain.forward.init(sequence);
                std::reverse(sequence.begin(), sequence.end());
                chain.reverse.init(sequence);
                indexed_chains.push_back(std::move(chain));
            }
            l = r;
        }
        if (indexed_chains.size() > 1) {
            indexed_starts = lis_detail::LisRankBits(n);
            for (const auto& chain : indexed_chains) indexed_starts.set(chain.first);
            indexed_starts.build();
        }
        if (indexed_chains.size() == 1 && indexed_chains.front().last == n - 1 &&
            indexed_chains.front().first == 0) {
            values = {};
        } else {
            values.init(std::move(flat));
        }
    }

    int path_lis(int u, int v) const {
        auto parts = hld.segments(u, v);
        if (!parts.count) return 0;
        if (parts.count == 1) {
            auto part = *parts.begin();
            if (part.l == part.r) return 1;
            if (!indexed_chains.empty()) {
                int id = indexed_starts.empty() ? 0 : indexed_starts.rank1(part.l + 1) - 1;
                if (id >= 0) {
                    const Chain& c = indexed_chains[id];
                    if (c.first <= part.l && part.r <= c.last) {
                        if (part.reverse) return c.reverse.range_lis(c.last - part.r, c.last - part.l);
                        return c.forward.range_lis(part.l - c.first, part.r - c.first);
                    }
                }
            }
            if (part.r - part.l >= 12) return values.range_lis(part.l, part.r, part.reverse);
        }
        lis_detail::PatienceTails tails;
        for (auto part : parts) {
            if (part.r - part.l >= 12) {
                values.append(part.l, part.r, part.reverse, tails);
            } else if (part.reverse) {
                for (int p = part.r; p >= part.l; --p) tails.push(values.values[p]);
            } else {
                for (int p = part.l; p <= part.r; ++p) tails.push(values.values[p]);
            }
        }
        return tails.size();
    }
};

// 建树 O(n)。单点修改 O(log n)，路径修改 O(h log n)。
// 查询最坏 O(h log n + k log(L+1))，h 为重链段数，k 为节点数，L 为答案。
// 边权模式的单边修改使用输入顺序编号，起始编号为 1。
template<bool OnEdges>
class NqDynamicTreePathLIS {
    using Layout = NqTreeValuePath<OnEdges>;
    Layout hld;
    DynamicRangeLIS values;

public:
    using Input = typename Layout::Input;
    using Edges = typename Layout::Edges;
    NqDynamicTreePathLIS() = default;
    NqDynamicTreePathLIS(Input input, const Edges& edges, int root = 1) {
        init(input, edges, root);
    }

    void init(Input input, const Edges& edges, int root = 1) {
        values.init(hld.build(input, edges, root));
    }

    void set(int id, ll value) { values.set(hld.item_index(id), value); }
    void add(int id, ll value) { values.add(hld.item_index(id), value); }

    void path_assign(int u, int v, ll value) {
        for (auto part : hld.segments(u, v)) values.assign(part.l, part.r, value);
    }

    void path_add(int u, int v, ll value) {
        for (auto part : hld.segments(u, v)) values.add(part.l, part.r, value);
    }

    void set(int u, int v, ll value) { path_assign(u, v, value); }
    void assign(int u, int v, ll value) { path_assign(u, v, value); }
    void add(int u, int v, ll value) { path_add(u, v, value); }

    int path_lis(int u, int v) const {
        return lis_detail::path_lis(values, hld.segments(u, v));
    }
};

using StaticTreePathLIS = NqStaticTreePathLIS<false>;
using DynamicTreePathLIS = NqDynamicTreePathLIS<false>;

}  // namespace nq
