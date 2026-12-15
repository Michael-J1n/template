#ifndef NQ_STATIC_MODE_BLOCK_CPP
#define NQ_STATIC_MODE_BLOCK_CPP

#include "mo_support.hpp"

// Precomputed modes for whole blocks, plus occurrence jumps at the edges.
struct StaticModeBlock {
    using ll = long long;
    StaticModeBlock() = default;
    StaticModeBlock(const std::vector<ll>& nums, int block = 0) { init(nums, block); }

    void init(const std::vector<ll>& nums, int block = 0) {
        n = nq::index_size(nums.size());
        width = block > 0 ? block : int(std::sqrt(std::max(1, n))) + 1;
        blocks = n / width + (n % width != 0);
        values = nq::unique_values(nums);
        a.resize(n);
        offsets.assign(values.size() + 1, 0);
        for (int i = 0; i < n; ++i) {
            a[i] = nq::value_rank(values, nums[i]);
            ++offsets[a[i] + 1];
        }
        for (size_t i = 1; i < offsets.size(); ++i) offsets[i] += offsets[i - 1];
        auto current = offsets;
        occurrence.resize(n);
        rank.resize(n);
        for (int i = 0; i < n; ++i) {
            rank[i] = current[a[i]]++;
            occurrence[rank[i]] = i;
        }

        runs.clear();
        for (int i = 0; i < n;) {
            int x = a[i], len = frequency(x);
            if (occurrence[offsets[x]] != i || occurrence[offsets[x + 1] - 1] != i + len - 1) {
                runs.clear();
                break;
            }
            runs.push_back(i);
            i += len;
        }
        if (!runs.empty()) {
            size_t size = runs.size();
            best.resize(2 * size);
            for (size_t i = 0; i < size; ++i) best[size + i] = a[runs[i]];
            for (size_t i = size - 1; i; --i) best[i] = better(best[2 * i], best[2 * i + 1]);
            return;
        }

        if (blocks <= 2) {
            best.clear();
            return;
        }
        best.resize(row_begin(blocks - 1));
        std::vector<int> count(values.size());
        for (int l = 1; l + 1 < blocks; ++l) {
            std::fill(count.begin(), count.end(), 0);
            int winner = a[start(l)], frequency = 0;
            for (int r = l; r + 1 < blocks; ++r) {
                int end = after(r);
                for (int i = start(r); i < end; ++i) {
                    int x = a[i], c = ++count[x];
                    if (c > frequency || (c == frequency && x < winner)) {
                        winner = x;
                        frequency = c;
                    }
                }
                best[row_begin(l) + (r - l)] = winner;
            }
        }
    }

    int count_id(int id, int l, int r) const {
        auto left = occurrence.begin() + offsets[id];
        auto right = occurrence.begin() + offsets[id + 1];
        return int(std::upper_bound(left, right, r) - std::lower_bound(left, right, l));
    }

    std::pair<ll, int> mode_pair(int l, int r) const {
        l = std::max(l, 0);
        r = std::min(r, n - 1);
        if (l > r) return {};
        if (!runs.empty()) return mode_runs(l, r);
        int left = l / width, right = r / width;
        int winner = int(values.size()), count = 0;
        if (left + 1 < right) {
            winner = best[row_begin(left + 1) + (right - left - 2)];
            count = count_id(winner, l, r);
        }
        auto check_left = [&](int i) {
            int x = a[i], p = rank[i], end = offsets[x + 1];
            if (p > offsets[x] && occurrence[p - 1] >= l) return;
            int need = std::max(1, count + (x >= winner));
            if (need > end - p || occurrence[p + need - 1] > r) return;
            while (need < end - p && occurrence[p + need] <= r) ++need;
            winner = x;
            count = need;
        };
        auto check_right = [&](int i) {
            int x = a[i], p = rank[i], begin = offsets[x];
            if (p + 1 < offsets[x + 1] && occurrence[p + 1] <= r) return;
            int need = std::max(1, count + (x >= winner));
            if (need > p - begin + 1 || occurrence[p - need + 1] < l) return;
            while (need <= p - begin && occurrence[p - need] >= l) ++need;
            winner = x;
            count = need;
        };
        if (left == right) {
            for (int i = l; i <= r; ++i) check_left(i);
        } else {
            for (int i = l; i < after(left); ++i) check_left(i);
            for (int i = r; i >= start(right); --i) check_right(i);
        }
        return {values[winner], count};
    }

    ll mode(int l, int r) const { return mode_pair(l, r).first; }

private:
    int n = 0, width = 1, blocks = 0;
    std::vector<ll> values;
    std::vector<int> a, offsets, occurrence, rank, best, runs;

    int frequency(int id) const { return offsets[id + 1] - offsets[id]; }

    int better(int x, int y) const {
        int cx = frequency(x), cy = frequency(y);
        if (cx != cy) return cx > cy ? x : y;
        return std::min(x, y);
    }

    std::pair<ll, int> mode_runs(int l, int r) const {
        if (a[l] == a[r]) return {values[a[l]], r - l + 1};
        auto left = std::upper_bound(runs.begin(), runs.end(), l);
        auto right = std::upper_bound(left, runs.end(), r) - 1;
        int winner = a[l], count = *left - l;
        auto check = [&](int x, int c) {
            if (c > count || (c == count && x < winner)) winner = x, count = c;
        };
        check(a[r], r - *right + 1);
        size_t first = runs.size() + (left - runs.begin()), last = runs.size() + (right - runs.begin());
        while (first < last) {
            if (first & 1) { int x = best[first++]; check(x, frequency(x)); }
            if (last & 1) { int x = best[--last]; check(x, frequency(x)); }
            first >>= 1, last >>= 1;
        }
        return {values[winner], count};
    }

    int start(int block) const { return block * width; }
    int after(int block) const { return int(std::min<ll>(n, ll(block + 1) * width)); }
    size_t row_begin(int l) const {
        size_t i = l - 1;
        return i * (2 * size_t(blocks - 2) - i + 1) / 2;
    }
};

#endif
