#include <bits/stdc++.h>
using namespace std;

/**
 * 二维静态区间可重复贡献操作查询；默认维护区间最小值
 * 
 * 复杂度：建表、空间 O(nm log(n+1) log(m+1))，查询 O(1)。
 * 每层只存有完整矩形的起点。
 */
template<class T>
struct ST2D {
    int n = 0, m = 0, K1 = 0, K2 = 0;
    vector<int> lg1, lg2;
    vector<T> st;
    ST2D() = default;
    T f(const T& x, const T& y) const {
        return min(x, y);
    }
    size_t id(int k1, int k2, int i, int j) const {
        return offset[level(k1, k2)] + size_t(i) * width(k2) + j;
    }
    ST2D(const vector<vector<T>>& a) : n(a.size()), m(n ? a[0].size() : 0), lg1(n + 1), lg2(m + 1) {
        if (!n || !m) return;
        for (int i = 2; i <= n; ++i) lg1[i] = lg1[i >> 1] + 1;
        for (int i = 2; i <= m; ++i) lg2[i] = lg2[i >> 1] + 1;
        K1 = lg1[n], K2 = lg2[m];
        offset.resize(size_t(K1 + 1) * (K2 + 1));
        size_t total = 0;
        for (int k1 = 0; k1 <= K1; ++k1) {
            for (int k2 = 0; k2 <= K2; ++k2) {
                offset[level(k1, k2)] = total;
                total += size_t(n - (1 << k1) + 1) * width(k2);
            }
        }
        st.resize(total);
        for (int i = 0; i < n; ++i) copy(a[i].begin(), a[i].end(), st.data() + size_t(i) * m);
        for (int k1 = 0; k1 <= K1; ++k1) {
            for (int k2 = 0; k2 <= K2; ++k2) {
                if (!k1 && !k2) continue;
                int rows = n - (1 << k1) + 1, cols = width(k2);
                T* out = st.data() + offset[level(k1, k2)];
                if (k1) {
                    const T* in = st.data() + offset[level(k1 - 1, k2)];
                    size_t gap = size_t(1 << (k1 - 1)) * cols;
                    size_t cells = size_t(rows) * cols;
                    for (size_t i = 0; i < cells; ++i) out[i] = f(in[i], in[i + gap]);
                } else {
                    const T* in = st.data() + offset[level(k1, k2 - 1)];
                    int stride = width(k2 - 1), gap = 1 << (k2 - 1);
                    for (int i = 0; i < rows; ++i, in += stride, out += cols) {
                        for (int j = 0; j < cols; ++j) out[j] = f(in[j], in[j + gap]);
                    }
                }
            }
        }
    }
    T query(int x1, int y1, int x2, int y2) const {
        x1 = max(x1, 0), y1 = max(y1, 0);
        x2 = min(x2, n - 1), y2 = min(y2, m - 1);
        if (x1 > x2 || y1 > y2) return numeric_limits<T>::max();
        int k1 = lg1[x2 - x1 + 1], k2 = lg2[y2 - y1 + 1];
        int nx = x2 - (1 << k1) + 1, ny = y2 - (1 << k2) + 1;
        const T* row1 = st.data() + id(k1, k2, x1, 0);
        const T* row2 = st.data() + id(k1, k2, nx, 0);
        return f(f(row1[y1], row2[y1]), f(row1[ny], row2[ny]));
    }

private:
    vector<size_t> offset;
    size_t level(int k1, int k2) const { return size_t(k1) * (K2 + 1) + k2; }
    int width(int k2) const { return m - (1 << k2) + 1; }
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
    Seg2D() = default;
    Seg2D(const vector<vector<T>>& a) {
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
        const T* row = st.data() + id(i, 0);
        T res = inf();
        for (l += m, r += m + 1; l < r; l >>= 1, r >>= 1) {
            if (l & 1) res = f(res, row[l++]);
            if (r & 1) res = f(res, row[--r]);
        }
        return res;
    }
    T query(int x1, int y1, int x2, int y2) const {
        if (!n || !m) return inf();
        x1 = max(x1, 0), y1 = max(y1, 0);
        x2 = min(x2, n - 1), y2 = min(y2, m - 1);
        if (x1 > x2 || y1 > y2) return inf();
        int cols[2 * numeric_limits<int>::digits], count = 0;
        for (int l = y1 + m, r = y2 + m + 1; l < r; l >>= 1, r >>= 1) {
            if (l & 1) cols[count++] = l++;
            if (r & 1) cols[count++] = --r;
        }
        T res = inf();
        auto fold = [&](int i) {
            const T* row = st.data() + id(i, 0);
            for (int j = 0; j < count; ++j) res = f(res, row[cols[j]]);
        };
        for (int l = x1 + n, r = x2 + n + 1; l < r; l >>= 1, r >>= 1) {
            if (l & 1) fold(l++);
            if (r & 1) fold(--r);
        }
        return res;
    }
};