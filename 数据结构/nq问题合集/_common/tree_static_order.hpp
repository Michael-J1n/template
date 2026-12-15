#pragma once

#include "mo_support.hpp"
#include "tree_path.hpp"

// Four persistent root histograms give all multiplicities on a vertex path.
template<bool TrackGlobalFrequencies, bool OnEdges = false>
struct NqTreeStaticOrder {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges, false>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;
    NqTreeStaticOrder() = default;
    NqTreeStaticOrder(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        auto flat = path.build(values, edges, root);
        int n = path.size(), count = path.value_count();
        keys = nq::unique_values(flat);
        consecutive = !keys.empty() && nq::ull(keys.back()) - nq::ull(keys.front()) == keys.size() - 1;
        roots.assign(size_t(n) + 1, 0);
        nodes.clear();
        nodes.push_back({});
        first_nonnegative = int(std::lower_bound(keys.begin(), keys.end(), 0LL) - keys.begin());
        mex_limit = 0;
        for (size_t i = first_nonnegative; i < keys.size() && keys[i] == mex_limit; ++i) ++mex_limit;
        maxima.clear();
        mex_prefix.clear();
        if (!count) return;
        int width = int(keys.size());
        size_t levels = width <= 1 ? 1 : 1 + 32 - __builtin_clz(unsigned(width - 1));
        nodes.reserve(std::min(size_t(count) * levels + 1, size_t(std::numeric_limits<int>::max())));

        std::vector<int> by_position(count);
        for (int u = 1; u <= n; ++u) {
            int p = path.value_index(u);
            if (p >= 0) by_position[p] = u;
        }
        std::vector<int> frequency(TrackGlobalFrequencies ? width : 0);
        for (int p = 0; p < count; ++p) {
            int u = by_position[p];
            int id = key_cut<false>(flat[p]);
            roots[u] = update(roots[path.parent_of(u)], 0, width, id);
            if constexpr (TrackGlobalFrequencies) ++frequency[id];
        }
        if constexpr (TrackGlobalFrequencies) {
            maxima.resize(size_t(width) * 2 - 1);
            build_maxima(frequency, 0, width, 0);
            global_mode = int(std::max_element(frequency.begin(), frequency.end()) - frequency.begin());
            if (mex_limit) {
                mex_prefix.resize(size_t(mex_limit) + 1);
                for (int i = 0; i < mex_limit; ++i) {
                    mex_prefix[i + 1] = mex_prefix[i] + frequency[first_nonnegative + i];
                }
            }
        }
    }

    int count_le(int u, int v, ll x) const {
        int rank = key_cut<true>(x);
        return rank ? prefix(path_roots(u, v), rank) : 0;
    }
    int count_lt(int u, int v, ll x) const {
        int rank = key_cut<false>(x);
        return rank ? prefix(path_roots(u, v), rank) : 0;
    }
    int count_between(int u, int v, ll lo, ll hi) const {
        if (lo > hi) return 0;
        int first = key_cut<false>(lo), last = key_cut<true>(hi);
        if (first >= last) return 0;
        Roots r = path_roots(u, v);
        if (!first) return prefix(r, last);
        if (last == int(keys.size())) return count(r) - prefix(r, first);
        return range_count(r, 0, int(keys.size()), first, last);
    }

    ll kth_smallest(int u, int v, int k) const { return kth(path_roots(u, v), k); }
    ll kth_largest(int u, int v, int k) const {
        Roots r = path_roots(u, v);
        int len = count(r);
        return k >= 1 && k <= len ? kth(r, len - k + 1) : 0;
    }
    ll median(int u, int v) const {
        Roots r = path_roots(u, v);
        int len = count(r);
        return kth(r, len / 2 + len % 2);
    }

    std::pair<ll, int> mode_pair(int u, int v) const {
        Roots r = path_roots(u, v);
        int len = count(r);
        if (!len) return {};
        int width = int(keys.size()), best = width, frequency = 0;
        if constexpr (TrackGlobalFrequencies) {
            int maximum = maxima.front(), total = path.value_count();
            if (len == total) return {keys[global_mode], maximum};
            if (maximum == 1) return {kth(r, 1), 1};
        }
        search_mode(r, 0, width, 0, len, best, frequency);
        return frequency ? std::pair<ll, int>{keys[best], frequency} : std::pair<ll, int>{};
    }
    ll mode(int u, int v) const { return mode_pair(u, v).first; }

    int mex(int u, int v) const {
        if (!mex_limit || !path.valid(u) || !path.valid(v)) return 0;
        int expected = first_nonnegative;
        find_gap(path_roots(u, v), 0, int(keys.size()), 0, expected);
        return expected - first_nonnegative;
    }

private:
    struct Node { int left = 0, right = 0, count = 0; };
    struct Roots { int u = 0, v = 0, lca = 0, before = 0; };
    Path path;
    std::vector<Node> nodes{1};
    std::vector<int> roots, maxima, mex_prefix;
    std::vector<ll> keys;
    int first_nonnegative = 0, mex_limit = 0;
    int global_mode = 0;
    bool consecutive = false;

    template<bool Inclusive>
    int key_cut(ll value) const {
        if (keys.empty() || value < keys.front()) return 0;
        if (value > keys.back()) return int(keys.size());
        if (consecutive) return int(nq::ull(value) - nq::ull(keys.front())) + Inclusive;
        if constexpr (Inclusive) return int(std::upper_bound(keys.begin(), keys.end(), value) - keys.begin());
        return nq::value_rank(keys, value);
    }

    Roots path_roots(int u, int v) const {
        int w = path.lca(u, v);
        if (!w) return {};
        int before = OnEdges ? w : path.parent_of(w);
        return {roots[u], roots[v], roots[w], roots[before]};
    }

    int update(int old, int lo, int hi, int id) {
        int current = nq::index_size(nodes.size());
        Node node = nodes[old];
        ++node.count;
        nodes.push_back(node);
        if (hi - lo > 1) {
            int mid = lo + (hi - lo) / 2;
            if (id < mid) nodes[current].left = update(node.left, lo, mid, id);
            else nodes[current].right = update(node.right, mid, hi, id);
        }
        return current;
    }
    int count(Roots r) const {
        return (nodes[r.u].count - nodes[r.lca].count) +
               (nodes[r.v].count - nodes[r.before].count);
    }
    template<int Node::*Child>
    Roots descend(Roots r) const {
        return {nodes[r.u].*Child, nodes[r.v].*Child,
                nodes[r.lca].*Child, nodes[r.before].*Child};
    }

    int prefix(Roots r, int rank) const {
        if (!rank) return 0;
        int answer = 0, lo = 0, hi = int(keys.size());
        if (rank == hi) return count(r);
        while (hi - lo > 1) {
            int mid = lo + (hi - lo) / 2;
            Roots left = descend<&Node::left>(r);
            if (rank <= mid) {
                r = left;
                hi = mid;
            } else {
                answer += count(left);
                r = descend<&Node::right>(r);
                lo = mid;
            }
        }
        return answer + (lo < rank ? count(r) : 0);
    }

    int range_count(Roots r, int lo, int hi, int first, int last) const {
        if (first <= lo && hi <= last) return count(r);
        int mid = lo + (hi - lo) / 2;
        if (last <= mid) return range_count(descend<&Node::left>(r), lo, mid, first, last);
        if (first >= mid) return range_count(descend<&Node::right>(r), mid, hi, first, last);
        return range_count(descend<&Node::left>(r), lo, mid, first, last) +
               range_count(descend<&Node::right>(r), mid, hi, first, last);
    }

    ll kth(Roots r, int k) const {
        if (k < 1 || k > count(r)) return 0;
        int lo = 0, hi = int(keys.size());
        while (hi - lo > 1) {
            int mid = lo + (hi - lo) / 2;
            Roots left = descend<&Node::left>(r);
            int smaller = count(left);
            if (k <= smaller) {
                r = left;
                hi = mid;
            } else {
                k -= smaller;
                r = descend<&Node::right>(r);
                lo = mid;
            }
        }
        return keys[lo];
    }

    int build_maxima(const std::vector<int>& freq, int lo, int hi, size_t node) {
        if (hi - lo == 1) return maxima[node] = freq[lo];
        int mid = lo + (hi - lo) / 2;
        int left = build_maxima(freq, lo, mid, node + 1);
        int right = build_maxima(freq, mid, hi, node + 2 * size_t(mid - lo));
        return maxima[node] = std::max(left, right);
    }

    int mode_bound(int length, size_t node) const {
        if constexpr (TrackGlobalFrequencies) {
            return length ? std::min(length, maxima[node]) : 0;
        }
        return length;
    }

    void search_mode(Roots r, int lo, int hi, size_t node, int length,
                     int& best, int& frequency) const {
        int bound = mode_bound(length, node);
        if (!bound || bound < frequency || (bound == frequency && lo >= best)) return;
        if (hi - lo == 1) {
            best = lo;
            frequency = length;
            return;
        }
        int mid = lo + (hi - lo) / 2;
        size_t lc = node + 1, rc = node + 2 * size_t(mid - lo);
        Roots left = descend<&Node::left>(r), right = descend<&Node::right>(r);
        int left_count = count(left), right_count = length - left_count;
        if (mode_bound(left_count, lc) >= mode_bound(right_count, rc)) {
            search_mode(left, lo, mid, lc, left_count, best, frequency);
            search_mode(right, mid, hi, rc, right_count, best, frequency);
        } else {
            search_mode(right, mid, hi, rc, right_count, best, frequency);
            search_mode(left, lo, mid, lc, left_count, best, frequency);
        }
    }

    // When a path contains every occurrence in a value range, all its keys are present.
    bool find_gap(Roots r, int lo, int hi, size_t node, int& expected) const {
        if (hi <= expected) return false;
        int limit = first_nonnegative + mex_limit;
        if (expected >= limit) return true;
        int length = count(r);
        if (!length) return true;
        if constexpr (TrackGlobalFrequencies) {
            bool complete = lo >= first_nonnegative && hi <= limit &&
                            length == mex_prefix[hi - first_nonnegative] - mex_prefix[lo - first_nonnegative];
            if (complete || (maxima[node] == 1 && length == hi - lo)) {
                expected = std::min(hi, limit);
                return expected == limit;
            }
        }
        if (hi - lo == 1) {
            ++expected;
            return false;
        }
        int mid = lo + (hi - lo) / 2;
        return find_gap(descend<&Node::left>(r), lo, mid, node + 1, expected) ||
               find_gap(descend<&Node::right>(r), mid, hi, node + 2 * size_t(mid - lo), expected);
    }
};

using TreeStaticOrder = NqTreeStaticOrder<false>;
using TreeStaticMode = NqTreeStaticOrder<true>;
