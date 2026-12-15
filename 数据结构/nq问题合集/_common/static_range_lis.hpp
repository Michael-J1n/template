#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <numeric>
#include <utility>
#include <vector>

#include "numeric.hpp"

namespace nq {

namespace lis_detail {

// For i <= j, D(i, j) = j - i - LIS(a[i..j)). For i > j it is zero.
// D(i, j) counts defect points with row >= i and column < j.
// Each row and column contains at most one point. A row without a point is -1.
// Tiskin, Fast Distance Multiplication of Unit-Monge Matrices, Algorithmica.
// https://doi.org/10.1007/s00453-013-9830-z
template<class Coord = int>
class LisDefects {
    static constexpr int small_size = 12;

    struct Point {
        Coord outer, middle;
        Point() = default;
        Point(int i, int j) : outer(Coord(i)), middle(Coord(j)) {}
    };

    std::unique_ptr<Point[]> rows, columns;
    std::unique_ptr<int[]> inverse, merged, partitioned, position;

    static size_t partition_size(int n, int leaf_size) {
        size_t size = 0;
        for (; n > leaf_size; n -= n / 2) size += n;
        return size;
    }

    // Min-plus product of the two distributions. The left input is listed in
    // row order and the right input in column order. Intermediate indices lie
    // in [lo, hi). Each child only receives active rows and columns.
    int multiply(const Point* a, int na, const Point* b, int nb,
                 int lo, int hi, int* result, Point* row_space, Point* col_space) {
        if (!na || !nb) {
            for (int i = 0; i < na; ++i) result[a[i].outer] = -1;
            for (int j = 0; j < nb; ++j) inverse[b[j].outer] = -1;
            return 0;
        }
        if (hi - lo == 1) {
            result[a[0].outer] = b[0].outer;
            inverse[b[0].outer] = a[0].outer;
            return 1;
        }

        int mid = lo + (hi - lo) / 2;
        int left_rows = 0, left_cols = 0;
        for (int i = 0; i < na; ++i) left_rows += a[i].middle < mid;
        for (int j = 0; j < nb; ++j) left_cols += b[j].middle < mid;
        int al = 0, ar = left_rows;
        int bl = 0, br = left_cols;
        for (int i = 0; i < na; ++i) {
            row_space[a[i].middle < mid ? al++ : ar++] = a[i];
        }
        for (int j = 0; j < nb; ++j) {
            col_space[b[j].middle < mid ? bl++ : br++] = b[j];
        }

        int low_size = multiply(row_space, left_rows, col_space, left_cols,
                                lo, mid, result, row_space + na, col_space + nb);
        int high_size = multiply(row_space + left_rows, na - left_rows,
                                 col_space + left_cols, nb - left_cols, mid, hi,
                                 result, row_space + na, col_space + nb);

        // The restricted products F and G are their child's distribution plus
        // the other half's boundary term. F - G is nondecreasing in each
        // coordinate. Walk its zero boundary over active rows and columns.
        int difference = (low_size - left_rows) + (nb - left_cols - high_size);
        int j = nb;
        constexpr int missing = std::numeric_limits<int>::max();
        for (int i = 0; i < na; ++i) {
            int row = a[i].outer;
            while (j > 0) {
                Point col = b[j - 1];
                int partner = inverse[col.outer];
                int step = col.middle < mid ? partner >= row : partner < row;
                if (difference < step) break;
                difference -= step;
                --j;
            }
            int boundary = difference < 0 ? missing : (j ? b[j - 1].outer : -1);
            int child_col = result[row];
            bool counted = child_col >= 0 && (j == nb || child_col < b[j].outer);

            // In a row of the lower split, G drops by 1. In a row of the
            // upper split, F stays fixed. The product's row drop is 1 at and
            // beyond the earlier (lower) or later (upper) threshold.
            if (a[i].middle < mid) {
                merged[i] = std::min(boundary, child_col < 0 ? missing : child_col);
                difference += !counted;
            } else {
                merged[i] = child_col < 0 ? missing : std::max(boundary, child_col);
                difference += counted;
            }
        }

        for (int k = 0; k < nb; ++k) inverse[b[k].outer] = -1;
        int size = 0;
        for (int i = 0; i < na; ++i) {
            int col = merged[i];
            result[a[i].outer] = col == missing ? -1 : col;
            if (col == missing) continue;
            inverse[col] = a[i].outer;
            ++size;
        }
        return size;
    }

    static void build_small(const int* rank, int n, int* result) {
        // 相邻两行的差第一次变成 1 的列，就是该行的缺陷点。
        std::array<int, small_size> previous{};
        std::array<int, small_size> tails;
        for (int i = n - 1; i >= 0; --i) {
            int count = 0, col = -1;
            for (int j = i; j < n; ++j) {
                int value = rank[j];
                if (!count || tails[count - 1] < value) tails[count++] = value;
                else *std::lower_bound(tails.begin(), tails.begin() + count, value) = value;
                if (col < 0 && count == previous[j]) col = j;
                previous[j] = count;
            }
            result[i] = col;
        }
    }

    void build(const int* rank, int n, int first, int* result, int* scratch) {
        if (n <= 2) {
            result[0] = n == 2 && rank[0] > rank[1] ? 1 : -1;
            result[n - 1] = -1;
            return;
        }
        if (n <= small_size) {
            build_small(rank, n, result);
            return;
        }
        int last = first + n - 1;
        if (rank[0] == first && rank[n - 1] == last && std::is_sorted(rank, rank + n)) {
            std::fill_n(result, n, -1);
            return;
        }
        if (rank[0] == last && rank[n - 1] == first &&
            std::is_sorted(rank, rank + n, [](int x, int y) { return x > y; })) {
            std::iota(result, result + n - 1, 1);
            result[n - 1] = -1;
            return;
        }
        int low = n / 2;
        int mid = first + low;
        int a = 0, b = low;
        for (int i = 0; i < n; ++i) scratch[rank[i] < mid ? a++ : b++] = rank[i];
        build(scratch, low, first, result, scratch + n);
        build(scratch + low, n - low, mid, result + low, scratch + n);

        // Restore the two subsequences' row/column positions. Each missing
        // position contributes its identity point, since its LIS ignores it.
        a = 0;
        b = low;
        for (int i = 0; i < n; ++i) position[rank[i] < mid ? a++ : b++] = i;
        std::fill_n(inverse.get(), n, -1);
        a = 0;
        b = low;
        int nr = 0, nc = 0;
        for (int i = 0; i < n; ++i) {
            if (rank[i] < mid) {
                int col = result[a++];
                if (col >= 0) rows[nr++] = {i, position[col]};
                inverse[i] = i;
            } else {
                rows[nr++] = {i, i};
                int col = result[b++];
                if (col >= 0) inverse[position[low + col]] = i;
            }
        }
        for (int j = 0; j < n; ++j) {
            if (inverse[j] >= 0) columns[nc++] = {j, inverse[j]};
        }

        std::fill_n(result, n, -1);
        // The LIS splits at a position between the low-value and high-value
        // subsequences. Taking the best split is min-plus on their defects.
        multiply(rows.get(), nr, columns.get(), nc, 0, n, result,
                 rows.get() + nr, columns.get() + nc);
    }

public:
    explicit LisDefects(int n)
        : rows(new Point[size_t(n) + partition_size(n, 1)]),
          columns(new Point[size_t(n) + partition_size(n, 1)]),
          inverse(new int[n]), merged(new int[n]), partitioned(new int[partition_size(n, small_size)]),
          position(new int[n]) {}

    std::vector<int> build(const std::vector<int>& rank) {
        int n = int(rank.size());
        std::vector<int> result(n);
        if (n) build(rank.data(), n, 0, result.data(), partitioned.get());
        return result;
    }
};

// One prefix count per machine word keeps the rank index succinct.
class LisRankBits {
    std::vector<uint64_t> bits;
    std::vector<int> prefix;

public:
    LisRankBits() = default;
    explicit LisRankBits(int n) : bits((size_t(n) + 63) / 64) {}

    bool empty() const { return prefix.empty(); }
    void set(int i) { bits[i / 64] |= uint64_t(1) << (i % 64); }

    int build() {
        prefix.resize(bits.size() + 1);
        for (size_t w = 0; w < bits.size(); ++w) {
            prefix[w + 1] = prefix[w] + __builtin_popcountll(bits[w]);
        }
        return prefix.back();
    }

    int rank1(int end) const {
        size_t word = size_t(end) / 64;
        unsigned offset = unsigned(end) % 64;
        int answer = prefix[word];
        if (offset) answer += __builtin_popcountll(bits[word] & ((uint64_t(1) << offset) - 1));
        return answer;
    }
};

// Wavelet matrix over defect columns. When the distribution is sparse, two
// bit vectors translate the original coordinates to occupied rows and columns.
class LisDefectRanks {
    struct Level {
        LisRankBits ones;
        int zeros = 0;
    };

    LisRankBits occupied_rows, occupied_cols;
    std::vector<Level> levels;
    int last_key = 0;

public:
    int build(std::vector<int> values) {
        occupied_rows = {};
        occupied_cols = {};
        levels.clear();
        int n = int(values.size());
        int points = int(std::count_if(values.begin(), values.end(), [](int x) { return x >= 0; }));
        if (points <= n / 2 || (n >= 4096 && 4LL * points <= 3LL * n)) {
            occupied_rows = LisRankBits(n);
            occupied_cols = LisRankBits(n);
            for (int i = 0; i < n; ++i) {
                if (values[i] < 0) continue;
                occupied_rows.set(i);
                occupied_cols.set(values[i]);
            }
            occupied_rows.build();
            occupied_cols.build();
            int next = 0;
            for (int x : values) {
                if (x >= 0) values[next++] = occupied_cols.rank1(x);
            }
            values.resize(points);
            n = points;
            last_key = n - 1;
        } else {
            last_key = n - (points == n);
            for (int& x : values) {
                if (x < 0) x = n;
            }
        }
        std::vector<int> next(n);
        for (unsigned shift = 0; n && unsigned(last_key) >> shift; ++shift) levels.emplace_back();
        for (int bit = int(levels.size()) - 1; bit >= 0; --bit) {
            auto& level = levels[levels.size() - 1 - bit];
            level.ones = LisRankBits(n);
            for (int i = 0; i < n; ++i) {
                if ((values[i] >> bit) & 1) level.ones.set(i);
            }
            level.zeros = n - level.ones.build();
            int zero = 0, one = level.zeros;
            for (int x : values) next[(x >> bit) & 1 ? one++ : zero++] = x;
            values.swap(next);
        }
        return points;
    }

    int count_less(int l, int r, int threshold) const {
        if (!occupied_rows.empty()) {
            l = occupied_rows.rank1(l);
            r = occupied_rows.rank1(r);
            if (l == r) return 0;
            threshold = occupied_cols.rank1(threshold);
            if (!threshold) return 0;
        }
        if (threshold > last_key) return r - l;
        int answer = 0, bit = int(levels.size());
        for (const auto& level : levels) {
            --bit;
            int left_ones = level.ones.rank1(l), right_ones = level.ones.rank1(r);
            if ((threshold >> bit) & 1) {
                answer += (r - l) - (right_ones - left_ones);
                l = level.zeros + left_ones;
                r = level.zeros + right_ones;
            } else {
                l -= left_ones;
                r -= right_ones;
            }
            if (l == r) break;
        }
        return answer;
    }
};

}  // namespace lis_detail

// 严格递增子序列长度。0-based，闭区间 [l,r]。空区间返回 0。
// 预处理 O(n log^2 n)，查询 O(log n)，索引 O(n log n) bits。
// 单调数组和整段查询 O(1)。相邻等值连续段可压缩成一个元素。
class StaticRangeLIS {
    int n = 0, whole_lis = 0;
    enum class Order { Mixed, Increasing, Nonincreasing };
    Order order = Order::Increasing;
    lis_detail::LisRankBits run_starts;
    lis_detail::LisDefectRanks index;

public:
    StaticRangeLIS() = default;
    explicit StaticRangeLIS(const std::vector<ll>& a) { init(a); }

    void init(const std::vector<ll>& a) {
        n = index_size(a.size());
        run_starts = {};
        index = {};
        int rises = 0, falls = 0;
        for (int i = 1; i < n; ++i) {
            rises += a[i - 1] < a[i];
            falls += a[i - 1] > a[i];
        }
        if (!rises) {
            order = Order::Nonincreasing;
            whole_lis = n ? 1 : 0;
            return;
        }

        int runs = rises + falls + 1;
        // On mixed input, only keep the extra index when it removes a
        // substantial fraction of the elements from defect preprocessing.
        bool compress = runs < n && (!falls || n - runs >= n / 8);
        std::vector<ll> reduced;
        if (compress) {
            run_starts = lis_detail::LisRankBits(n);
            if (falls) {
                reduced.reserve(runs);
                reduced.push_back(a.front());
            }
            for (int i = 1; i < n; ++i) {
                if (a[i] == a[i - 1]) continue;
                run_starts.set(i);
                if (falls) reduced.push_back(a[i]);
            }
            run_starts.build();
        }
        if (!falls) {
            order = Order::Increasing;
            whole_lis = runs;
            return;
        }
        order = Order::Mixed;

        // Break ties by decreasing position so that equal values cannot
        // appear in an increasing sequence of ranks.
        const auto& sequence = compress ? reduced : a;
        int size = int(sequence.size());
        std::vector<int> rank(size);
        {
            std::vector<int> positions(size);
            std::iota(positions.begin(), positions.end(), 0);
            std::sort(positions.begin(), positions.end(), [&](int x, int y) {
                return sequence[x] == sequence[y] ? x > y : sequence[x] < sequence[y];
            });
            for (int i = 0; i < size; ++i) rank[positions[i]] = i;
        }
        auto defects = size <= UINT16_MAX ? lis_detail::LisDefects<uint16_t>(size).build(rank)
                                          : lis_detail::LisDefects<int>(size).build(rank);
        whole_lis = size - index.build(std::move(defects));
    }

    int range_lis(int l, int r) const {
        l = std::max(l, 0);
        r = std::min(r, n - 1);
        if (l > r) return 0;
        if (l == r || order == Order::Nonincreasing) return 1;
        if (order == Order::Increasing && run_starts.empty()) return r - l + 1;
        if (l == 0 && r == n - 1) return whole_lis;
        if (!run_starts.empty()) {
            l = run_starts.rank1(l + 1);
            r = run_starts.rank1(r + 1);
        }
        int len = r - l + 1;
        if (order == Order::Increasing || len == 1) return len;
        // Every defect has column > row, so rows beyond r cannot contribute.
        return len - index.count_less(l, r + 1, r + 1);
    }
};

}  // namespace nq
