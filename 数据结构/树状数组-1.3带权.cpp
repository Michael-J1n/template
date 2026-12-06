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
    void clear() { fill(c.begin(), c.end(), 0); }
};

/**
 * 单点修改、区间带权和
 * 下标：0-based，查询区间为闭区间 [l,r]
 * query(l,r) = a[l] + 2*a[l+1] + ... + (r-l+1)*a[r]
 * 复杂度：O(log n) 改查
 */
struct WeightedBIT1 {
    BIT<long long> b0, b1;
    WeightedBIT1(int n) : b0(n), b1(n) {}
    void add(int i, long long d) { b0.add(i, d), b1.add(i, i * d); }
    void set(int i, long long val) { add(i, val - b0.get(i)); }
    long long query(int l, int r) { return b1.range_sum(l, r) - 1LL * (l - 1) * b0.range_sum(l, r); }
};

/**
 * 固定权重数组下的单点修改、区间带权和
 * 下标：0-based，查询闭区间 [l,r]
 * 复杂度：O(log n) 改查
 */
struct WeightedBIT2 {
    vector<long long> w;
    BIT<long long> bit;
    WeightedBIT2(const vector<long long>& w) : w(w), bit(w.size()) {}
    void add(int i, long long d) { bit.add(i, d * w[i]); }
    void set(int i, long long val) { bit.set(i, val * w[i]); }
    long long query(int l, int r) { return bit.range_sum(l, r); }
};

/**
 * 动态权重数组下的单点修改、区间带权和
 * 下标：0-based，查询闭区间 [l,r]
 * 
 * 功能：
 * 初始化：给定权重数组 w，初始 a 全为 0
 * add(i,d)：a[i] 增加 d
 * set(i,val)：设置 a[i] = val
 * add_w(i,d)：w[i] 增加 d
 * set_w(i,val)：设置 w[i] = val
 * query(l,r)：返回区间内 a[i]*w[i] 之和
 * 
 * 复杂度：O(log n) 改查
 */
struct WeightedBIT3 {
    vector<long long> a, w;
    BIT<long long> bit;
    WeightedBIT3(const vector<long long>& w) : a(w.size()), w(w), bit(w.size()) {}
    void add(int i, long long d) { bit.add(i, d * w[i]), a[i] += d; }
    void set(int i, long long val) { add(i, val - a[i]); }
    void add_w(int i, long long d) { bit.add(i, d * a[i]), w[i] += d; }
    void set_w(int i, long long val) { add_w(i, val - w[i]); }
    long long query(int l, int r) { return bit.range_sum(l, r); }
};