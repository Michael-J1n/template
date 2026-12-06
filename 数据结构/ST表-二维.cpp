#include <bits/stdc++.h>
using namespace std;

/**
 * 二维静态区间可重复贡献操作查询；默认维护区间最小值
 * 
 * 复杂度：初始化 O(nmlognlogm)，查询 O(1)
 */
template<class T>
struct ST2D {
    int n, m, K1, K2;
    vector<int> lg1, lg2;
    vector<T> st;
    ST2D() = default;
    T f(const T& x, const T& y) const {
        return min(x, y);
    }
    size_t id(int k1, int k2, int i, int j) const { return (((size_t(k1) * (K2 + 1) + k2) * n + i) * m + j); }
    ST2D(const vector<vector<T>>& a) {
        n = a.size(), m = a[0].size();
        lg1.assign(n + 1, 0), lg2.assign(m + 1, 0);
        for (int i = 2; i <= n; ++i) lg1[i] = lg1[i >> 1] + 1;
        for (int i = 2; i <= m; ++i) lg2[i] = lg2[i >> 1] + 1;
        K1 = lg1[n], K2 = lg2[m];
        st.resize(1LL * (K1 + 1) * (K2 + 1) * n * m);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) st[id(0, 0, i, j)] = a[i][j];
        }
        for (int k1 = 0; k1 <= K1; ++k1) {
            for (int k2 = 0; k2 <= K2; ++k2) {
                if (!k1 && !k2) continue;
                int len1 = 1 << k1, len2 = 1 << k2;
                if (k1) {
                    int half = len1 >> 1;
                    for (int i = 0; i + len1 <= n; ++i) {
                        for (int j = 0; j + len2 <= m; ++j) st[id(k1, k2, i, j)] = f(st[id(k1 - 1, k2, i, j)], st[id(k1 - 1, k2, i + half, j)]);
                    }
                } else {
                    int half = len2 >> 1;
                    for (int i = 0; i + len1 <= n; ++i) {
                        for (int j = 0; j + len2 <= m; ++j) st[id(k1, k2, i, j)] = f(st[id(k1, k2 - 1, i, j)], st[id(k1, k2 - 1, i, j + half)]);
                    }
                }
            }
        }
    }
    T query(int x1, int y1, int x2, int y2) const {
        x1 = max(x1, 0), y1 = max(y1, 0);
        x2 = min(x2, n - 1), y2 = min(y2, m - 1);
        if (x1 > x2 || y1 > y2) return INT_MAX;
        int k1 = lg1[x2 - x1 + 1], k2 = lg2[y2 - y1 + 1];
        int nx = x2 - (1 << k1) + 1, ny = y2 - (1 << k2) + 1;
        T a = f(st[id(k1, k2, x1, y1)], st[id(k1, k2, nx, y1)]);
        T b = f(st[id(k1, k2, x1, ny)], st[id(k1, k2, nx, ny)]);
        return f(a, b);
    }
};


/** 
 * 注意：这个空间 nmlognlogm 可能会被某些题卡 MLE，可以换成下面这个二维线段树
 * 空间 nm，缺点是查询需要 lognlogm 时间
*/
template<class T>
struct Seg2D {
    int n = 0, m = 0;
    vector<T> st;
    T f(const T& x, const T& y) const {
        return min(x, y);
    }
    T inf() const { return numeric_limits<T>::max(); }
    size_t id(int i, int j) const { return size_t(i) * (m << 1) + j; }
    ST2D() = default;
    ST2D(const vector<vector<T>>& a) {
        n = a.size();
        m = n ? a[0].size() : 0;
        if (!n || !m) return;
        st.assign(4ULL * n * m, inf());
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) st[id(i + n, j + m)] = a[i][j];
            for (int j = m - 1; j > 0; --j) st[id(i + n, j)] = f(st[id(i + n, j << 1)], st[id(i + n, j << 1 | 1)]);
        }
        for (int i = n - 1; i > 0; --i) {
            for (int j = 1; j < (m << 1); ++j) st[id(i, j)] = f(st[id(i << 1, j)], st[id(i << 1 | 1, j)]);
        }
    }
    T get(int i, int l, int r) const {
        T res = inf();
        for (l += m, r += m + 1; l < r; l >>= 1, r >>= 1) {
            if (l & 1) res = f(res, st[id(i, l++)]);
            if (r & 1) res = f(res, st[id(i, --r)]);
        }
        return res;
    }
    T query(int x1, int y1, int x2, int y2) const {
        if (!n || !m) return inf();
        x1 = max(x1, 0), y1 = max(y1, 0);
        x2 = min(x2, n - 1), y2 = min(y2, m - 1);
        if (x1 > x2 || y1 > y2) return inf();
        T res = inf();
        for (int l = x1 + n, r = x2 + n + 1; l < r; l >>= 1, r >>= 1) {
            if (l & 1) res = f(res, get(l++, y1, y2));
            if (r & 1) res = f(res, get(--r, y1, y2));
        }
        return res;
    }
};