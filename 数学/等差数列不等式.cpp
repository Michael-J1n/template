#include <bits/stdc++.h>
using namespace std;

/**
 * 功能：求 a + (a + 1) + ... + (a + x) <= n 的最大整数 x
 * 参数：a, n 均为非负 long long
 * 返回：最大合法 x，无解返回 -1
 * 复杂度：O(1)
 */
long long arith_solve(long long a, long long n) {
    if (a > n) return -1;
    double b = 2.0 * a + 1;
    long long x = 4.0 * (n - a) / (sqrt(b * b + 8.0 * (n - a)) + b) + 0.5;
    unsigned long long p = x, q = x + 1;
    if (p & 1) q /= 2;
    else p /= 2;
    unsigned long long t = p * q;
    if (t > (unsigned long long)n) return x - 1;
    return a <= (n - (long long)t) / (x + 1) ? x : x - 1;
}
// 常见用法：int mx = arith_solve(1, n) + 1; 求满足 1+2+..+mx<=n 的最大 mx

/**
 * 功能：求 a + (a + 1) + ... + (a + x) == n 的非负整数解 x
 * 参数：a, n 均为非负 long long
 * 返回：合法 x，无解返回 -1
 * 复杂度：O(1)
 */
long long arith_exact(long long a, long long n) {
    if (a > n) return -1;
    double b = 2.0 * a + 1;
    long long x = 4.0 * (n - a) / (sqrt(b * b + 8.0 * (n - a)) + b) + 0.5;
    unsigned long long p = x, q = x + 1;
    if (p & 1) q /= 2;
    else p /= 2;
    unsigned long long t = p * q;
    if (t > (unsigned long long)n) return -1;
    long long r = n - (long long)t;
    return r % (x + 1) == 0 && r / (x + 1) == a ? x : -1;
}