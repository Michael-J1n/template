#include <bits/stdc++.h>
using namespace std;

vector<int> nxtGt(const vector<int>& a) {
    int n = a.size();
    vector<int> res(n);
    for (int i = n - 1; i >= 0; --i) {
        int p = i + 1;
        while (p < n && a[p] <= a[i]) p = res[p];
        res[i] = p;
    }
    return res;
}

/**
 * PrefixMaxSum：查询静态区间前缀最大值之和
 *
 * query(l,r) = sum_{i=l}^r max(a[l..i])
 * 接口：PrefixMaxSum(a), query(l,r)
 * 适用：静态数组，支持任意区间查询，不支持修改。区间为 0-based 闭区间。
 * 如果需要前缀最小值之和，把 nxtGt 换为 nxtLs，并在 better 中比较 a[x] <= a[y]。
 * 如果需要的是后缀，把数组 reverse 传入，注意下标转换 i<->n-1-i（0-based下）。
 * m 为 [l,r] 的最左最大值位置。沿严格 next-greater 链，m 正好是最后一个不越过 r 的点。
 * suffix[i] 是从 i 到 n-1 的前缀最大值和，前一段的贡献为 suffix[l] - suffix[m]。
 * int 下标、32 位块内掩码下，建表、空间 O(n)，查询 O(1)。
 */
struct PrefixMaxSum {
    int n, LOG;
    vector<int> a;
    PrefixMaxSum(const vector<int>& a)
        : n(a.size()), LOG(n ? __lg(n) + 1 : 0), a(a), suffix(n + 1), mask(n) {
        auto next = nxtGt(a);
        for (int i = n - 1; i >= 0; --i) suffix[i] = suffix[next[i]] + 1LL * a[i] * (next[i] - i);
        if (!n) return;
        int blocks = (n - 1) / 32 + 1;
        st.resize(__lg(blocks) + 1);
        st[0].resize(blocks);
        for (int b = 0; b < blocks; ++b) {
            int first = b * 32, len = min(32, n - first);
            unsigned active = 0;
            for (int i = 0; i < len; ++i) {
                while (active) {
                    int j = __lg(active);
                    if (better(first + j, first + i) == first + j) break;
                    active ^= 1u << j;
                }
                mask[first + i] = active |= 1u << i;
            }
            st[0][b] = first + __builtin_ctz(active);
        }
        for (int k = 1; k < int(st.size()); ++k) {
            int half = 1 << (k - 1);
            st[k].resize(blocks - 2 * half + 1);
            const auto& prev = st[k - 1];
            for (int b = 0; b < int(st[k].size()); ++b) st[k][b] = better(prev[b], prev[b + half]);
        }
    }

    long long query(int l, int r) const {
        int m = argmax(l, r);
        return suffix[l] - suffix[m] + 1LL * a[m] * (r - m + 1);
    }

private:
    // suffix[i] 累计 i 到链尾的贡献；相减得到包含起点、不包含终点的一段。
    vector<long long> suffix;
    vector<unsigned> mask;
    vector<vector<int>> st;
    int better(int x, int y) const { return a[x] >= a[y] ? x : y; }
    int within(int l, int r) const {
        return (l / 32) * 32 + __builtin_ctz(mask[r] & (~0u << (l % 32)));
    }
    int argmax(int l, int r) const {
        int first = l / 32, last = r / 32;
        int ans = within(l, first == last ? r : first * 32 + 31);
        if (first == last) return ans;
        if (first + 1 < last) {
            int k = __lg(last - first - 1);
            ans = better(ans, better(st[k][first + 1], st[k][last - (1 << k)]));
        }
        return better(ans, within(last * 32, r));
    }
};