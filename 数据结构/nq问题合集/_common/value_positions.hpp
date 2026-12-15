#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <unordered_map>
#include <vector>
#include "numeric.hpp"

namespace nq {

// One node per position, shared by the disjoint treaps of equal values.
template<bool MexOnly = false>
struct ValuePositions {
    struct Neighbors { int prev, next; };
    struct Change { Neighbors old_value, new_value; };

    template<class OnPrevious>
    void init(const std::vector<ll>& initial, OnPrevious previous) {
        int n = index_size(initial.size());
        values.assign(initial.begin(), initial.end());
        nodes.assign(size_t(n) + 1, {});
        roots.clear();
        small_roots.fill(0);
        if constexpr (MexOnly) {
            roots.reserve(std::count_if(values.begin(), values.end(),
                                       [this](ll x) { return track(x) && !small(x); }));
        } else {
            roots.reserve(n);
        }
        state = uint64_t(std::chrono::steady_clock::now().time_since_epoch().count());
        // While building, each root slot holds the rightmost position and
        // size stores the parent on the unprocessed right spine.
        for (int p = 0; p < n; ++p) {
            if (!track(values[p])) continue;
            int& top = root_slot(values[p]);
            previous(p, top - 1);
            int id = p + 1;
            prepare(id);
            while (top && nodes[top].priority < nodes[id].priority) {
                int keep = nodes[top].size;
                pull(top);
                nodes[id].left = top;
                top = keep;
            }
            if (top) nodes[top].right = id;
            nodes[id].size = top;
            top = id;
        }
        for (int& top : small_roots) finish(top);
        for (auto& [value, top] : roots) finish(top);
    }

    void init(const std::vector<ll>& initial) {
        init(initial, [](int, int) {});
    }

    int size() const { return int(values.size()); }
    int distinct_values() const {
        int count = int(roots.size());
        for (int root : small_roots) count += root != 0;
        return count;
    }
    ll at(int p) const { return values[p]; }
    int count_eq(int l, int r, ll x) const {
        int id = root_of(x);
        return order(id, r + 2) - order(id, l + 1);
    }
    bool contains(int l, int r, ll x) const {
        int id = root_of(x), lo = l + 1, hi = r + 1;
        while (id) {
            if (id < lo) id = nodes[id].right;
            else if (id > hi) id = nodes[id].left;
            else return true;
        }
        return false;
    }

    Change set(int p, ll value) {
        int id = p + 1;
        Change change{{-1, -1}, {-1, -1}};
        if (track(values[p])) {
            int& old = root_slot(values[p]);
            change.old_value = around(old, id);
            old = erase(old, id);
            if (!old && !small(values[p])) roots.erase(values[p]);
        }
        if (track(value)) {
            int& root = root_slot(value);
            change.new_value = around(root, id);
            prepare(id);
            root = insert(root, id);
        }
        values[p] = value;
        return change;
    }

private:
    struct Node {
        int left = 0, right = 0, size = 0;
        uint32_t priority = 0;
    };
    std::vector<ll> values;
    std::vector<Node> nodes{1};
    std::unordered_map<ll, int, Hash64> roots;
    std::array<int, MexOnly ? 64 : 0> small_roots{};
    uint64_t state = 0;

    static bool small(ll value) {
        return MexOnly && ull(value) < 64;
    }
    int& root_slot(ll value) {
        if constexpr (MexOnly) if (small(value)) return small_roots[size_t(value)];
        return roots[value];
    }
    int root_of(ll value) const {
        if constexpr (MexOnly) if (small(value)) return small_roots[size_t(value)];
        auto it = roots.find(value);
        return it == roots.end() ? 0 : it->second;
    }
    void finish(int& top) {
        while (top) {
            int parent = nodes[top].size;
            pull(top);
            if (!parent) break;
            top = parent;
        }
    }
    bool track(ll value) const {
        if constexpr (MexOnly) return value >= 0 && value <= size();
        return true;
    }
    void prepare(int id) {
        state += 0x9e3779b97f4a7c15ULL;
        nodes[id] = {0, 0, 1, uint32_t(hash64(state) >> 32)};
    }
    void pull(int root) {
        Node& u = nodes[root];
        u.size = nodes[u.left].size + nodes[u.right].size + 1;
    }
    int rotate_right(int root) {
        int child = nodes[root].left;
        nodes[root].left = nodes[child].right;
        nodes[child].right = root;
        pull(root);
        pull(child);
        return child;
    }
    int rotate_left(int root) {
        int child = nodes[root].right;
        nodes[root].right = nodes[child].left;
        nodes[child].left = root;
        pull(root);
        pull(child);
        return child;
    }
    int insert(int root, int id) {
        if (!root) return id;
        Node& u = nodes[root];
        if (id < root) {
            u.left = insert(u.left, id);
            if (nodes[u.left].priority > u.priority) return rotate_right(root);
        } else {
            u.right = insert(u.right, id);
            if (nodes[u.right].priority > u.priority) return rotate_left(root);
        }
        pull(root);
        return root;
    }
    int merge(int left, int right) {
        if (!left || !right) return left | right;
        if (nodes[left].priority >= nodes[right].priority) {
            nodes[left].right = merge(nodes[left].right, right);
            pull(left);
            return left;
        }
        nodes[right].left = merge(left, nodes[right].left);
        pull(right);
        return right;
    }
    int erase(int root, int id) {
        if (root == id) return merge(nodes[root].left, nodes[root].right);
        if (id < root) nodes[root].left = erase(nodes[root].left, id);
        else nodes[root].right = erase(nodes[root].right, id);
        pull(root);
        return root;
    }
    int order(int root, int id) const {
        int result = 0;
        while (root) {
            const Node& u = nodes[root];
            if (id <= root) root = u.left;
            else {
                result += nodes[u.left].size + 1;
                root = u.right;
            }
        }
        return result;
    }
    Neighbors around(int root, int id) const {
        int prev = 0, next = 0;
        while (root && root != id) {
            if (id < root) next = root, root = nodes[root].left;
            else prev = root, root = nodes[root].right;
        }
        if (root) {
            int left = nodes[root].left, right = nodes[root].right;
            if (left) {
                while (nodes[left].right) left = nodes[left].right;
                prev = left;
            }
            if (right) {
                while (nodes[right].left) right = nodes[right].left;
                next = right;
            }
        }
        return {prev - 1, next - 1};
    }
};

}  // namespace nq
