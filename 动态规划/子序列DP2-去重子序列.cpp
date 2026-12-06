#include <bits/stdc++.h>
using namespace std;
const int mod = 998244353;

/**
 * 功能：统计本质不同的非空子序列个数；s 为小写字母字符串
 * 
 * 写法 1：按照下标去重，原理是记录 last[x] 并在转移时把 last[x] 的贡献去掉
 * 
 * 复杂度：O(n)
 */
long long countDistinct(const string& s) {
    int n = s.size();
    // f[i] = 以 s[i] 作为结尾的本质不同非空子序列个数
    // dp[i] = 前缀 s[0~i] 中本质不同非空子序列个数
    // 转移时考虑之前的所有本质不同子序列，s[i] 单独为子序列，以及 s[i] 接在之前的本质不同子序列之后三种情况；但要去掉在 last 处统计的重复贡献
    vector<long long> dp(n), f(n);
    vector<int> last(26, -1);  // 若为数字序列，用 unordered_map<int, int>
    for (int i = 0; i < n; ++i) {
        int c = s[i] - 'a';
        long long pre = (i ? dp[i - 1] : 0);
        f[i] = (pre + 1) % mod;
        dp[i] = (pre + f[i]) % mod;
        if (last[c] != -1) dp[i] = (dp[i] - f[last[c]] + mod) % mod;
        last[c] = i;
    }
    return dp[n - 1];
}

/**
 * 若需要按照长度分类
 * 复杂度：O(n^2)
 */
vector<long long> countDistinct2(const string& s) {
    int n = s.size();
    // dp[j] = 当前前缀中长度为 j 的本质不同子序列个数
    // f[c][j] = 当前前缀中以字符 c 结尾，长度为 j 的本质不同子序列个数
    vector<long long> dp(n + 1);
    vector f(26, vector<long long>(n + 1));
    dp[0] = 1;
    for (int i = 0; i < n; ++i) {
        int c = s[i] - 'a';
        for (int j = i + 1; j >= 1; --j) {
            dp[j] += dp[j - 1] - f[c][j];
            f[c][j] = dp[j - 1];
        }
    }
}

/**
 * 写法 2：按照值去重，原理是按照值域开 dp 数组，并在 ndp[x] 记录后把 dp[x] 直接覆盖掉
 */
long long countDistinct3(const vector<int>& a) {
    // res：当前前缀中本质不同的非空子序列个数
    // f[x]：当前前缀中以值 x 结尾的本质不同子序列个数
    int n = a.size();
    vector<long long> f(n);
    long long res = 0;
    for (int x : a) {
        long long nfx = (res + 1) % mod;
        res = (res + nfx - f[x] + mod) % mod;
        f[x] = nfx;
    }
    return res;
}

/**
 * 更一般的，所有按照本质不同子序列来去重的子序列 DP，都可以按照这个思路进行。
 * 记 res 为当前前缀中本质不同子序列的汇总答案，f[x] 为以值为 x 结尾的子序列的汇总答案；
 * 即有：枚举当前元素 x，将 x 接在所有已有子序列末尾，有：
 * 1. nf[x] <- f,res（不管去重，先用之前的 f 与 res 值更新 f[x]）
 * 2. nres = res + nf[x] - f[x]（将 res 中的旧 f[x] 替换为 nf[x]）
 * 
 * 例如：求所有本质不同的非空非降子序列元素个数
 * 记 res 为当前前缀中所有本质不同非空非降子序列元素个数，f[x] 为以 x 结尾的本质不同非空非降子序列元素个数，那么有：
 * nf[x] = 1 + sum_{y<=x}f[x]（可以把 f 放在树状数组/线段树上进行高效 range add）
 * nres = res + nf[x] - f[x]
 */