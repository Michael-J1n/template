#include <bits/stdc++.h>
using namespace std;

/**
 * 数列前几项：
 * x:              0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19 20
 * lowbit(x):      0  1  2  1  4  1  2  1  8  1  2  1  4  1  2  1 16  1  2  1  4
 * lowbit_sum(x):  0  1  3  4  8  9 11 12 20 21 23 24 28 29 31 32 48 49 51 52 56
 */

/** 计算 lowbit(x) */
long long lowbit(long long x) {
    return x & -x;
}

/**
 * 功能：计算 lowbit 的前缀和
 * 参数：n，右端点（n >= 0）
 * 返回：sum(lowbit(i)), i ∈ [1, n]
 * 复杂度：O(log n)
 */
long long lowbit_sum(long long n) {
    long long res = 0;
    for (long long x = 1; x <= n; x <<= 1) {
        res += x * (n / x - n / x / 2);
        if (x > n / 2) break;
    }
    return res;
}