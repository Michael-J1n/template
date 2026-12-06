#include <bits/stdc++.h>
using namespace std;

template<class T>
struct BIT {
    int n;
    vector<long long> c;  // c[i] = sum of nums[i-lowbit(i)...i-1]
    BIT(int _n) : n(_n) { c.resize(n + 1); }
    BIT(vector<T>& a) : n(a.size()) {
        c.resize(n + 1);
        for (int i = 1; i <= n; ++i) c[i] = a[i - 1];
        for (int i = 1; i <= n; ++i) {
            int j = i + (i & -i);
            if (j <= n) c[j] += c[i];
        }
    }
    void add(int id, T val) {
        ++id;
        for (int i = id; i <= n; i += i & -i) c[i] += val;
    }
    void set(int id, T val) { add(id, val - get(id)); }
    long long pref_sum(int id) {
        ++id;
        long long sum = 0;
        for (int i = id; i >= 1; i &= i - 1) sum += c[i];
        return sum;
    }
    long long range_sum(int l, int r) {
        if (l > r) return 0;
        return pref_sum(r) - (l ? pref_sum(l - 1) : 0);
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
    void clear() { fill(c.begin(), c.end(), 0); }
};

/**
 * 动态权值集合（支持重复元素、前 k 小/大元素求和）
 * 
 * 功能：
 * 初始化：支持用数组以及最大值域初始化；数组中需要放所有可能出现的值，会内部自动离散化
 * add(x, d)：插入 d 个 x，d 为负数时表示删除
 * erase(x)：删除一个 x
 * query(k)：返回前 k 小元素之和
 * query_max(k)：返回前 k 大元素之和
 * clear()：清空集合
 * 
 * 复杂度：初始化 O(V log V)，查询 O(log V)
 */
template<class T>
struct KSmallestSum {
    vector<T> vs;
    BIT<long long> cnt, sum;
    long long sz = 0;
    KSmallestSum(int MXV) : vs(MXV + 1), cnt(MXV + 1), sum(MXV + 1) { iota(vs.begin(), vs.end(), 0); }
    KSmallestSum(vector<T>& a) : vs(a), cnt(0), sum(0) {
        sort(vs.begin(), vs.end()); vs.erase(unique(vs.begin(), vs.end()), vs.end());
        cnt = BIT<long long>(vs.size()), sum = BIT<long long>(vs.size());
    }
    void add(T x, int d = 1) {
        int id = lower_bound(vs.begin(), vs.end(), x) - vs.begin();
        cnt.add(id, d), sum.add(id, 1LL * x * d), sz += d;
    }
    void erase(T x) { add(x, -1); }
    long long query(long long k) {
        if (!k) return 0;
        int id = cnt.kth(k);
        long long c = cnt.pref_sum(id - 1), s = sum.pref_sum(id - 1);
        return s + (k - c) * vs[id];
    }
    long long query_max(long long k) { return query(sz) - query(sz - k); }
    void clear() { cnt.clear(), sum.clear(), sz = 0; }
};