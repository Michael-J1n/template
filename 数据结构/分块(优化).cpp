#include <bits/stdc++.h>
using namespace std;

/**
 * 区间分块模板 1（不需要维护排序块）
 * 此模板以区间加、区间和查询为例
 * 
 * 将数列分为每块大小为 B 的块，对于 [l,r] 的操作，左右散块暴力，中间整块使用懒标记
 * 
 * 复杂度：初始化 O(n)；修改/查询 O(B + n / B)
 * 
 * 注意：
 * 1. 查询整块时记住考虑 tag[b] 带来的额外信息
 * 2. 初始化记得要用 a 数组初始化信息
 */
struct blockDecomposition1 {
    int n, B, m;                            // n: array length; B: block size; m: block number
    vector<long long> a;                    // a: maintained array without lazy tags
    vector<long long> sum;                  // sum: sum of a in each block without lazy tags
    vector<long long> tag;                  // tag: lazy add tag for each block
    // element id -> block id: i -> i/B
    // block b's range: [b * B, min(n - 1, (b + 1) * B - 1)]
    blockDecomposition1(const vector<long long>& nums) {
        n = nums.size();
        B = sqrt(n) + 1;
        m = n ? (n - 1) / B + 1 : 0;
        a = nums;
        sum.assign(m, 0);
        tag.assign(m, 0);
        for (int b = 0; b < m; ++b) {
            unsigned long long v = 0;
            for (int i = b * B; i < end(b); ++i) v += a[i];
            sum[b] = (long long)v;
        }
    }
    void apply(int i, long long v) {
        a[i] = (long long)((unsigned long long)a[i] + v);
        sum[i / B] = (long long)((unsigned long long)sum[i / B] + v);
    }
    void add(int l, int r, long long v) {
        int first = l / B, last = r / B;
        for (int b = first; b <= last; ++b) {
            int low = max(l, b * B), high = min(r + 1, end(b));
            if (low == b * B && high == end(b)) {
                tag[b] = (long long)((unsigned long long)tag[b] + v);
            } else {
                for (int i = low; i < high; ++i) a[i] = (long long)((unsigned long long)a[i] + v);
                sum[b] = (long long)(sum[b] + (unsigned long long)v * (high - low));
            }
        }
    }
    long long query(int l, int r) {
        unsigned long long res = 0;
        for (int b = l / B, last = r / B; b <= last; ++b) {
            int low = max(l, b * B), high = min(r + 1, end(b));
            res += (unsigned long long)tag[b] * (high - low);
            if (low == b * B && high == end(b)) res += sum[b];
            else for (int i = low; i < high; ++i) res += a[i];
        }
        return (long long)res;
    }
private:
    int end(int b) const { return b * B + min(B, n - b * B); }
};

/**
 * 区间分块模板 2（需要维护排序块）
 * 此模板以查询 [l, r] 内在值域 [x, y] 内的元素个数计数为例
 * 
 * 将数列分为每块大小为 B 的块，对于 [l,r] 的操作，左右散块暴力，中间整块使用懒标记
 * 
 * 复杂度：初始化 O(n log B)；区间修改 O(B log B + n/B)，查询 O(B + (n/B) log B)
 * 
 * 注意：
 * 1. 查询时记住考虑 tag[b] 带来的额外信息
 * 2. 初始化记得要用 a 数组初始化信息
 */
struct blockDecomposition2 {
    int n, B, m;                            // n:   array length; B: block size; m: block number; 
    vector<long long> a;                    // a:   maintained array
    vector<long long> tag;                  // tag: lazy tag for each block
    vector<vector<long long>> s;            // s:   sorted list for each block
    // element id -> block id: i -> i/B
    // block b's range: [b * B, min( n - 1, (b + 1) * B - 1 )]
    blockDecomposition2(const vector<long long>& nums) {
        n = nums.size();
        B = sqrt(n) + 1;
        m = n ? (n - 1) / B + 1 : 0;
        a = nums;
        tag.assign(m, 0);
        s.resize(m);
        for (int i = 0; i < m; ++i) s[i].reserve(B);
        for (int i = 0; i < n; ++i) {
            int id = i / B;
            s[id].emplace_back(a[i]);
        }
        for (int i = 0; i < m; ++i) ranges::sort(s[i]);
    }
    void rebuild(int b) {
        auto& vec = s[b];
        vec.clear();
        for (int i = b * B; i < min(n, (b + 1) * B); ++i) vec.emplace_back(a[i]);
        ranges::sort(vec);
    }
    void add(int l, int r, long long v) {
        if (!v) return;
        for (int b = l / B, last = r / B; b <= last; ++b) {
            int first = b * B, past = end(b);
            int low = max(l, first), high = min(r + 1, past);
            if (low == first && high == past) {
                tag[b] = actual(tag[b], v);
                continue;
            }
            if (tag[b]) {
                for (int i = first; i < past; ++i) a[i] = actual(a[i], tag[b]);
                for (auto& x : s[b]) x = actual(x, tag[b]);
                tag[b] = 0;
            }
            if (high == low + 1) {
                auto& values = s[b];
                auto from = lower_bound(values.begin(), values.end(), a[low]);
                auto to = lower_bound(values.begin(), values.end(), a[low] + v);
                if (to <= from) move_backward(to, from, from + 1);
                else move(from + 1, to, from), --to;
                apply(low, v);
                *to = a[low];
            } else {
                for (int i = low; i < high; ++i) apply(i, v);
                rebuild(b);
            }
        }
    }
    bool check(int i, long long x, long long y) {
        long long cur = actual(a[i], tag[i / B]);
        return x <= cur && cur <= y;
    }
    int query(int l, int r, long long x, long long y) {  // note: when answering queries, consider the tag information!
        if (x > y) return 0;
        int res = 0;
        for (int b = l / B, last = r / B; b <= last; ++b) {
            int low = max(l, b * B), high = min(r + 1, end(b));
            long long d = tag[b];
            if (low == b * B && high == end(b)) {
                const auto& values = s[b];
                long long mn = actual(values.front(), d), mx = actual(values.back(), d);
                if (x > mx || y < mn) continue;
                auto left = x <= mn ? values.begin() : lower_bound(values.begin(), values.end(), unshift(x, d));
                auto right = y >= mx ? values.end() : upper_bound(left, values.end(), unshift(y, d));
                res += right - left;
            } else {
                for (int i = low; i < high; ++i) {
                    long long cur = actual(a[i], d);
                    res += x <= cur && cur <= y;
                }
            }
        }
        return res;
    }
private:
    int end(int b) const { return b * B + min(B, n - b * B); }
    static long long actual(long long x, long long d) { return (long long)((unsigned long long)x + d); }
    static long long unshift(long long x, long long d) { return (long long)((unsigned long long)x - d); }
    void apply(int i, long long v) {  // note: after making brutely apply on single points, must rebuild the partial block
        // int b = i / B
        a[i] += v;
    }
};
