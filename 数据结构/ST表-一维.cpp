#include <bits/stdc++.h>
using namespace std;

/**
 * ST 表
 * 区间静态且可重复贡献二元操作的 RMQ
 * 
 * 支持：
 * ST(a,0/1)：使用 a 数组初始化；模式 0 为求 min，1 为求 max
 * arg(l,r)：返回区间 [l,r] 最小/最大值的最左侧下标
 * query(l,r)：返回区间 [l,r] 的最小/最大值
 * 
 * 复杂度：建表 O(nlogn)，查询 O(1)
 */
template<class T>
struct ST {
    int n, K, mode;
    vector<T> a;
    vector<int> lg;
    vector<vector<int>> st;
    int f(int x, int y) const {
        if (a[x] == a[y]) return min(x, y);
        if (mode == 0) return a[x] < a[y] ? x : y;
        return a[x] > a[y] ? x : y;
    }
    ST(const vector<T>& _a, int _mode = 0) : a(_a), mode(_mode) {
        n = a.size();
        lg.assign(n + 1, 0);
        for (int i = 2; i <= n; ++i) lg[i] = lg[i >> 1] + 1;
        K = lg[n];
        st.assign(K + 1, vector<int>(n));
        for (int i = 0; i < n; ++i) st[0][i] = i;
        for (int k = 1; k <= K; ++k) {
            int len = 1 << k, half = len >> 1;
            for (int i = 0; i + len <= n; ++i) {
                st[k][i] = f(st[k - 1][i], st[k - 1][i + half]);
            }
        }
    }
    int arg(int l, int r) const {
        int k = lg[r - l + 1];
        return f(st[k][l], st[k][r - (1 << k) + 1]);
    }
    T query(int l, int r) const { return a[arg(l, r)]; }
};

/**
 * 支持区间可重复贡献：gcd/AND/OR 的 ST 表
 * 自定义方法 f(x, y)，可以为 gcd(x,y) / x&y / x|y
 */
template<class T>
struct ST2 {
    int n, K;
    vector<int> lg;
    vector<vector<T>> st;
    T f(T x, T y) {
        return gcd(x, y);
    }
    ST2(const vector<T>& a) {
        n = a.size();
        lg.assign(n + 1, 0);
        for (int i = 2; i <= n; ++i) lg[i] = lg[i >> 1] + 1;
        K = lg[n];
        st.assign(K + 1, vector<T>(n));
        st[0] = a;
        for (int k = 1; k <= K; ++k) {
            int len = 1 << k, half = len >> 1;
            for (int i = 0; i + len <= n; ++i) {
                st[k][i] = f(st[k - 1][i], st[k - 1][i + half]);
            }
        }
    }
    T query(int l, int r) const {
        int k = lg[r - l + 1];
        return f(st[k][l], st[k][r - (1 << k) + 1]);
    }
};