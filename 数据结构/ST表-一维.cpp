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
 * 查询 O(1)。小表直接倍增，大表用块内单调掩码和块间稀疏表。
 * 块长为 32 时，在 int 下标范围内大表的建表时间、空间均为 O(n)。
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
    ST(const vector<T>& _a, int _mode = 0) : n(_a.size()), mode(_mode), a(_a), lg(n + 1) {
        for (int i = 2; i <= n; ++i) lg[i] = lg[i >> 1] + 1;
        K = lg[n];
        if (!n) return;
        int size = n;
        if (n >= (1 << 17)) {
            mask.resize(n);
            size = (n - 1) / 32 + 1;
        }
        st.resize(lg[size] + 1);
        st[0].resize(size);
        if (mask.empty()) {
            iota(st[0].begin(), st[0].end(), 0);
        } else {
            for (int b = 0; b < size; ++b) {
                int first = b * 32, len = min(32, n - first);
                unsigned bits = 0;
                for (int i = 0; i < len; ++i) {
                    while (bits) {
                        int j = __lg(bits);
                        if (f(first + j, first + i) == first + j) break;
                        bits ^= 1u << j;
                    }
                    mask[first + i] = bits |= 1u << i;
                }
                st[0][b] = first + __builtin_ctz(bits);
            }
        }
        for (int k = 1; k < int(st.size()); ++k) {
            int len = 1 << k, half = len >> 1;
            st[k].resize(size - len + 1);
            const auto& prev = st[k - 1];
            for (int i = 0; i <= size - len; ++i) st[k][i] = f(prev[i], prev[i + half]);
        }
    }
    int arg(int l, int r) const {
        if (mask.empty()) return table_arg(l, r);
        int first = l / 32, last = r / 32;
        int x = inside(l, first == last ? r : first * 32 + 31);
        if (first == last) return x;
        if (first + 1 < last) x = f(x, table_arg(first + 1, last - 1));
        return f(x, inside(last * 32, r));
    }
    T query(int l, int r) const { return a[arg(l, r)]; }

private:
    vector<unsigned> mask;
    int inside(int l, int r) const {
        unsigned bits = mask[r] & (~0u << (l % 32));
        return (l / 32) * 32 + __builtin_ctz(bits);
    }
    int table_arg(int l, int r) const {
        int k = lg[r - l + 1];
        return f(st[k][l], st[k][r - (1 << k) + 1]);
    }
};

/**
 * 支持区间可重复贡献：gcd/AND/OR 的 ST 表
 * 自定义方法 f(x, y)，可以为 gcd(x,y) / x&y / x|y
 * 只存完整区间。
 */
template<class T>
struct ST2 {
    int n, K;
    vector<int> lg;
    vector<vector<T>> st;
    T f(T x, T y) {
        return gcd(x, y);
    }
    ST2(const vector<T>& a) : n(a.size()), lg(n + 1) {
        for (int i = 2; i <= n; ++i) lg[i] = lg[i >> 1] + 1;
        K = lg[n];
        st.resize(K + 1);
        st[0] = a;
        for (int k = 1; k <= K; ++k) {
            int len = 1 << k, half = len >> 1;
            st[k].resize(n - len + 1);
            const auto& prev = st[k - 1];
            for (int i = 0; i <= n - len; ++i) st[k][i] = f(prev[i], prev[i + half]);
        }
    }
    T query(int l, int r) const {
        int k = lg[r - l + 1];
        // f 保留原来的签名，自定义合并只读取状态。
        return const_cast<ST2*>(this)->f(st[k][l], st[k][r - (1 << k) + 1]);
    }
};