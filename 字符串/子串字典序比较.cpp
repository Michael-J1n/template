#include <bits/stdc++.h>
using namespace std;

/**
 * 静态字符串子串字典序比较
 * 下标：0-based，查询区间为闭区间 [l,r]
 *
 * 功能：
 * lcp(i,j)：查询后缀 s[i...] 与 s[j...] 的最长公共前缀长度
 * compare(l1,r1,l2,r2)：比较两个子串的字典序
 * 返回 -1 表示小于，0 表示相等，1 表示大于
 *
 * 复杂度：O(n log n) 预处理及空间，O(1) 查询
 * 注：字符串哈希可以做 O(n) 预处理，O(logn) 查询但空间更少的子串字典序比较
 */
struct SubstrCompare {
    int n;
    vector<int> sa, rk, lg;
    vector<vector<int>> st;
    SubstrCompare(const string& s) : n(s.size()), sa(n), rk(n), lg(n + 1) {
        if (!n) return;
        iota(sa.begin(), sa.end(), 0);
        sort(sa.begin(), sa.end(), [&](int i, int j) { return (unsigned char)s[i] < (unsigned char)s[j]; });
        int m = 1;
        for (int i = 1; i < n; ++i) m += s[sa[i]] != s[sa[i - 1]], rk[sa[i]] = m - 1;
        vector<int> y(n), t(n), c(n);
        for (int k = 1; k < n && m < n; k <<= 1) {
            int p = 0;
            for (int i = n - k; i < n; ++i) y[p++] = i;
            for (int i : sa) if (i >= k) y[p++] = i - k;
            fill(c.begin(), c.begin() + m, 0);
            for (int i : y) ++c[rk[i]];
            for (int i = 1; i < m; ++i) c[i] += c[i - 1];
            for (int i = n - 1; i >= 0; --i) sa[--c[rk[y[i]]]] = y[i];
            t[sa[0]] = 0;
            for (int i = 1; i < n; ++i) {
                int a = sa[i - 1], b = sa[i], x = a + k < n ? rk[a + k] : -1, z = b + k < n ? rk[b + k] : -1;
                t[b] = t[a] + (rk[a] != rk[b] || x != z);
            }
            rk.swap(t);
            m = rk[sa[n - 1]] + 1;
        }
        vector<int> h(n);
        for (int i = 0, k = 0; i < n; ++i) {
            if (!rk[i]) {
                k = 0;
                continue;
            }
            int j = sa[rk[i] - 1];
            while (i + k < n && j + k < n && s[i + k] == s[j + k]) ++k;
            h[rk[i]] = k;
            if (k) --k;
        }
        for (int i = 2; i <= n; ++i) lg[i] = lg[i / 2] + 1;
        st.resize(lg[n] + 1); st[0] = move(h);
        for (int k = 1; k <= lg[n]; ++k) {
            st[k].resize(n - (1 << k) + 1);
            for (int i = 0; i + (1 << k) <= n; ++i) st[k][i] = min(st[k - 1][i], st[k - 1][i + (1 << (k - 1))]);
        }
    }
    int lcp(int i, int j) {
        if (i == j) return n - i;
        int l = min(rk[i], rk[j]) + 1, r = max(rk[i], rk[j]), k = lg[r - l + 1];
        return min(st[k][l], st[k][r - (1 << k) + 1]);
    }
    int compare(int l1, int r1, int l2, int r2) {
        int a = r1 - l1 + 1, b = r2 - l2 + 1, k = lcp(l1, l2);
        if (k >= min(a, b)) return (a > b) - (a < b);
        return rk[l1] < rk[l2] ? -1 : 1;
    }
};