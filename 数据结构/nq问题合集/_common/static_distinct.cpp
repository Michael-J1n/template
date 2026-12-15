#ifndef NQ_STATIC_DISTINCT_CPP
#define NQ_STATIC_DISTINCT_CPP

#include <algorithm>
#include <unordered_map>
#include "count_fenwick.hpp"
#include "numeric.hpp"

// Sweep right endpoints. An earlier occurrence becomes a duplicate exactly
// when the next copy is reached, so there is one Fenwick update per repeat.
struct StaticDistinct {
    using ll = long long;
    StaticDistinct() = default;
    StaticDistinct(const std::vector<ll>& nums) { init(nums); }

    void init(const std::vector<ll>& nums) {
        n = nq::index_size(nums.size());
        queries.clear();
        previous.clear();
        ordered = n < 2 || monotone(nums);
        if (ordered) {
            auto equal = std::adjacent_find(nums.begin(), nums.end());
            if (equal != nums.end()) {
                previous.resize(n);
                for (int i = 1; i < n; ++i) previous[i] = previous[i - 1] + (nums[i - 1] != nums[i]);
            }
            if (previous.empty()) std::vector<int>().swap(previous);
            return;
        }
        std::unordered_map<ll, int, nq::Hash64> last;
        last.reserve(n);
        for (int i = 0; i < n; ++i) {
            auto [it, fresh] = last.try_emplace(nums[i], i);
            if (!fresh) {
                if (previous.empty()) previous.assign(n, -1);
                previous[i] = it->second;
                it->second = i;
            }
        }
        if (previous.empty()) std::vector<int>().swap(previous);
    }

    int add_query(int l, int r) {
        int id = nq::index_size(queries.size());
        queries.push_back({std::max(l, 0), std::min(r, n - 1)});
        return id;
    }

    std::vector<int> solve_distinct() const {
        std::vector<int> result(queries.size());
        if (!n || queries.empty()) return result;
        if (previous.empty()) {
            for (size_t i = 0; i < queries.size(); ++i) {
                auto [l, r] = queries[i];
                if (l <= r) result[i] = r - l + 1;
            }
            return result;
        }
        if (ordered) {
            for (size_t i = 0; i < queries.size(); ++i) {
                auto [l, r] = queries[i];
                if (l <= r) result[i] = previous[r] - previous[l] + 1;
            }
            return result;
        }
        int first = n, last = -1;
        ll total = 0;
        for (auto [l, r] : queries) if (l <= r) {
            first = std::min(first, l);
            last = std::max(last, r);
            total += r - l + 1;
        }
        if (last < 0) return result;
        if (total <= last - first + 1) {
            for (size_t i = 0; i < queries.size(); ++i) {
                auto [l, r] = queries[i];
                for (int p = l; p <= r; ++p) result[i] += previous[p] < l;
            }
            return result;
        }
        std::vector<int> head(last - first + 1, -1), next(queries.size());
        for (int i = 0; i < int(queries.size()); ++i) {
            auto [l, r] = queries[i];
            if (l > r) continue;
            next[i] = head[r - first];
            head[r - first] = i;
        }
        nq::CountFenwick duplicates(last - first + 1);
        int total_duplicates = 0;
        for (int r = first; r <= last; ++r) {
            if (previous[r] >= first) {
                ++total_duplicates;
                duplicates.add(previous[r] - first, 1);
            }
            for (int i = head[r - first]; i != -1; i = next[i]) {
                int l = queries[i].first;
                result[i] = (r - l + 1) - (total_duplicates - duplicates.prefix(l - first));
            }
        }
        return result;
    }

private:
    int n = 0;
    bool ordered = false;
    std::vector<int> previous;
    std::vector<std::pair<int, int>> queries;

    static bool monotone(const std::vector<ll>& nums) {
        bool ascending = nums.front() <= nums.back();
        if (ascending) {
            return std::adjacent_find(nums.begin(), nums.end(),
                                      [](ll a, ll b) { return a > b; }) == nums.end();
        }
        return std::adjacent_find(nums.begin(), nums.end(),
                                  [](ll a, ll b) { return a < b; }) == nums.end();
    }
};

#endif
