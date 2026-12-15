#include <bits/stdc++.h>
using namespace std;

// 前置条件：输入值与 threshold 均非负；最大值必须小到足以分配并筛选 O(max(a)) 的数组

struct UFS {
    int n, cc;
    vector<int> pa, sz;
    UFS(int _n) : n(_n), cc(_n) {
        pa.resize(n), sz.resize(n);
        for (int i = 0; i < n; ++i) pa[i] = i, sz[i] = 1;
    }
    int find(int x) {
        if (pa[x] != x) pa[x] = find(pa[x]);
        return pa[x];
    }
    void unite(int x, int y) {
        int px = find(x), py = find(y);
        if (px == py) return;
        if (sz[px] < sz[py]) swap(px, py);
        pa[py] = px;
        sz[px] += sz[py], sz[py] = 0, --cc;
    }
    bool check(int x, int y) {
        return find(x) == find(y);
    }
    int size(int x) {
        return sz[find(x)];
    }
};

/**
 * 最小质因子筛
 * spf[x] 表示 x 的最小质因子
 *
 * 复杂度：
 * O(V log log V)
 */
vector<int> getSPF(int x) {
    vector<int> spf(size_t(x) + 1);
    iota(spf.begin(), spf.end(), 0);
    for (int i = 2; i <= x / i; ++i) {
        if (spf[i] != i) continue;
        for (long long j = 1LL * i * i; j <= x; j += i) {
            if (spf[j] == j) spf[j] = i;
        }
    }
    return spf;
}

static bool connect_through_zero(const vector<int>& a, int threshold, UFS& s) {
    auto zero = find(a.begin(), a.end(), 0);
    if (zero == a.end()) return false;
    int z = int(zero - a.begin());
    for (int i = 0; i < s.n; ++i) {
        if (!a[i] || a[i] > threshold) s.unite(z, i);
    }
    return true;
}

/**
 * gcd 下标并查集；按公共质因子连通
 *
 * 点是数组下标 i；若 gcd(a[i], a[j]) > 1，则 i 和 j 连通
 *
 * 复杂度：
 * O(V log log V + n log V)
 */
UFS gcdIndexUFS(vector<int>& a) {
    int n = a.size(), mx = 0;
    for (auto& x : a) mx = max(mx, x);
    UFS s(n);
    if (mx <= 1 || connect_through_zero(a, 1, s)) return s;
    vector<int> spf = getSPF(mx);
    vector<int> first(size_t(mx) + 1, -1);
    for (int i = 0; i < n; ++i) {
        int x = a[i];
        while (x > 1) {    // 每次取出最小质因子合并
            int p = spf[x];
            if (first[p] == -1) first[p] = i;
            else s.unite(i, first[p]);
            while (x % p == 0) x /= p;
        }
    }
    return s;
}

/**
 * gcd 阈值下标并查集；按公共因子 > threshold 连通
 *
 * 点是数组下标 i；若 gcd(a[i], a[j]) > threshold，则 i 和 j 联通
 *
 * 复杂度：
 * O(V log V + n)
 */
UFS gcdIndexThresholdUFS(vector<int>& a, int threshold) {
    int n = a.size(), mx = 0;
    for (auto& x : a) mx = max(mx, x);
    UFS s(n);
    if (threshold >= mx || connect_through_zero(a, threshold, s)) return s;
    vector<int> id(size_t(mx) + 1, -1);
    for (int i = 0; i < n; ++i) {
        if (a[i] <= threshold) continue;
        if (id[a[i]] == -1) id[a[i]] = i;
        else s.unite(i, id[a[i]]);
    }
    // 只需考虑有至少两个不同倍数的 d。
    for (int d = threshold + 1; d <= mx / 2; ++d) {  // 枚举大于阈值的 d | a[i], d | a[j]
        int first = -1;
        for (long long x = d; x <= mx; x += d) {
            if (id[x] == -1) continue;
            if (first == -1) first = id[x];
            else s.unite(first, id[x]);
        }
    }
    return s;
}

/**
 * gcd 值域并查集；按 gcd(x, y) > threshold 连通
 *
 * 点是正整数原值 1..mx，0 号不参与合并。若 gcd(x, y) > threshold，则 x 和 y 连通。
 *
 * 复杂度：
 * O(V log V)
 */
UFS gcdValueUFS(int mx, int threshold) {
    UFS s(mx + 1);
    if (threshold >= mx / 2) return s;
    for (int d = threshold + 1; d <= mx / 2; ++d) {
        for (long long x = 2LL * d; x <= mx; x += d) s.unite(d, int(x));
    }
    return s;
}
