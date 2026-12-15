#include <bits/stdc++.h>
using namespace std;

template<class T>
struct BIT {
    int n;
    vector<long long> c;  // c[i] = sum of nums[i-lowbit(i)...i-1]
    BIT(int _n) : n(_n) {
        c.resize(n + 1);
    }
    BIT(vector<T>& a) : n(a.size()) {
        c.resize(n + 1);
        for (int i = 1; i <= n; ++i) c[i] = a[i - 1];
        for (int i = 1; i <= n; ++i) {
            int j = i + (i & -i);
            if (j <= n) c[j] = static_cast<long long>(static_cast<unsigned long long>(c[j]) + c[i]);
        }
    }
    void add(int id, T val) {
        ++id;
        for (int i = id; i <= n; i += i & -i) {
            if constexpr (is_integral_v<T>) c[i] = static_cast<long long>(static_cast<unsigned long long>(c[i]) + val);
            else c[i] += val;
        }
    }
    void set(int id, T val) {
        unsigned long long delta = static_cast<unsigned long long>(val) - get(id);
        for (int i = id + 1; i <= n; i += i & -i)
            c[i] = static_cast<long long>(delta + c[i]);
    }
    long long pref_sum(int id) {
        ++id;
        unsigned long long sum = 0;
        for (int i = id; i >= 1; i &= i - 1) sum += c[i];
        return static_cast<long long>(sum);
    }
    long long range_sum(int l, int r) {
        if (l > r) return 0;
        return static_cast<long long>(static_cast<unsigned long long>(pref_sum(r)) - (l ? pref_sum(l - 1) : 0));
    }
    long long get(int id) { return range_sum(id, id); }
    int kth(long long k) {
        int pos = 0;
        for (int i = __lg(n); ~i; --i) {
            int nxt = pos + (1 << i);
            if (nxt <= n && c[nxt] < k) pos = nxt, k -= c[nxt];
        }
        // return pos - 1;  // 最大下标使得前缀和 < k
        return pos;         // 最小下标使得前缀和 >= k
    }
};

/**
 * 给定 n 个二维点 points，以及 q 个询问 [a,b,c,d] qs，求在 [a,c] x [b,d] 范围内（含边界）的点有多少个
 * 
 * 本质上是二维偏序计数：计算有多少对 (x,y) 满足 a<=x<=c && b<=y<=d
 * 类似差分扫描线思想的转化：count(x1<=x<=x2, y1<=y<=y2) = count(x<=x2, y1<=y<=y2) - count(x<x1, y1<=y<=y2)
 * 将 x 维度建立为按顺序遍历的“时间维度”，y 维度需要查询&&修改当前时刻满足在值域范围内的点数，使用树状数组维护即可
 * 
 * 复杂度：点和事件排序 O(n log(n+1) + q log(q+1))，扫描 O((n+q) log(m+1))，m 为不同 y 值数。
 * 前置条件：每个询问矩形满足 x1<=x2、y1<=y2
 */
struct Query {
    int x1, y1, x2, y2;
};
vector<long long> count2D(vector<pair<int, int>> points, const vector<Query>& qs) {
    struct Event {
        int x, lo, hi, id;
    };
    int n = points.size(), q = qs.size();
    vector<int> ys;
    ys.reserve(n);
    for (auto& [x, y] : points) ys.emplace_back(y);
    sort(ys.begin(), ys.end());
    ys.erase(unique(ys.begin(), ys.end()), ys.end());
    vector<Event> evs;
    evs.reserve(size_t(q) * 2);
    for (int i = 0; i < q; ++i) {
        auto& [x1, y1, x2, y2] = qs[i];
        int lo = lower_bound(ys.begin(), ys.end(), y1) - ys.begin();
        int hi = upper_bound(ys.begin() + lo, ys.end(), y2) - ys.begin() - 1;
        if (lo <= hi) {
            evs.emplace_back(x1, lo, hi, -i - 1);
            evs.emplace_back(x2, lo, hi, i + 1);
        }
    }
    sort(points.begin(), points.end());
    sort(evs.begin(), evs.end(), [&](auto& a, auto& b) {
        return a.x == b.x ? a.id < b.id : a.x < b.x;
    });
    BIT<int> tr(ys.size());
    vector<long long> res(q);
    int j = 0;
    for (auto& [x, lo, hi, id] : evs) {
        while (j < n && (points[j].first < x || (id > 0 && points[j].first == x))) {
            int y = lower_bound(ys.begin(), ys.end(), points[j].second) - ys.begin();
            tr.add(y, 1);
            ++j;
        }
        if (id < 0) res[-id - 1] -= tr.range_sum(lo, hi);
        else res[id - 1] += tr.range_sum(lo, hi);
    }
    return res;
}
