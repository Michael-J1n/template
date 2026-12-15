#ifndef NQ_STATIC_MEX_CPP
#define NQ_STATIC_MEX_CPP

#include <algorithm>
#include <vector>
#include "numeric.hpp"

// A mex never exceeds the mex of the full array. Store only last positions
// for values below that bound in persistent prefix versions.
struct StaticMex {
    using ll = long long;
    StaticMex() = default;
    StaticMex(const std::vector<ll>& a) { init(a); }

    void init(const std::vector<ll>& a) {
        n = nq::index_size(a.size());
        limit = 0;
        if (std::find(a.begin(), a.end(), 0LL) == a.end()) {
            std::vector<int>().swap(roots);
            std::vector<Node>().swap(nodes);
            return;
        }
        std::vector<unsigned char> present(size_t(n) + 1);
        for (ll x : a) if (x >= 0 && x <= n) present[size_t(x)] = 1;
        while (present[limit]) ++limit;
        roots.assign(size_t(n) + 1, 0);
        nodes.clear();
        size_t updates = 0;
        for (ll x : a) updates += x >= 0 && x < limit;
        int levels = limit > 1 ? 1 + (32 - __builtin_clz(unsigned(limit - 1))) : 1;
        size_t capacity = updates * size_t(levels) + 1;
        nodes.reserve(std::min(capacity, size_t(std::numeric_limits<int>::max())));
        nodes.push_back({});
        for (int i = 0; i < n; ++i) {
            roots[i + 1] = roots[i];
            if (a[i] >= 0 && a[i] < limit) {
                roots[i + 1] = update(roots[i], 0, limit, int(a[i]), i + 1);
            }
        }
    }

    int mex(int l, int r) const {
        l = std::max(l, 0);
        r = std::min(r, n - 1);
        if (l > r || !limit) return 0;
        int lo = 0, hi = limit, root = roots[r + 1];
        if (nodes[root].min_last > l) return limit;
        while (hi - lo > 1) {
            int mid = lo + (hi - lo) / 2;
            int left = nodes[root].left;
            if (nodes[left].min_last <= l) {
                root = left;
                hi = mid;
            } else {
                root = nodes[root].right;
                lo = mid;
            }
        }
        return lo;
    }

private:
    struct Node { int left = 0, right = 0, min_last = 0; };
    int n = 0, limit = 0;
    std::vector<int> roots;
    std::vector<Node> nodes;

    int update(int old, int l, int r, int value, int pos) {
        int u = nq::index_size(nodes.size());
        Node node = nodes[old];
        nodes.push_back(node);
        if (r - l == 1) {
            nodes[u].min_last = pos;
            return u;
        }
        int mid = l + (r - l) / 2;
        if (value < mid) node.left = update(node.left, l, mid, value, pos);
        else node.right = update(node.right, mid, r, value, pos);
        node.min_last = std::min(nodes[node.left].min_last, nodes[node.right].min_last);
        nodes[u] = node;
        return u;
    }
};

#endif
