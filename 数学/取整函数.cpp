#include <bits/stdc++.h>
using namespace std;

int floordiv(int a, int b) { // b>0
    if (b < 0) a = -a, b = -b;
    if (a >= 0) return a / b;
    return - ((-a + b - 1) / b);
}

int ceildiv(int a, int b) { // b>0
    if (b < 0) a = -a, b = -b;
    if (a >= 0) return (a + b - 1) / b;
    return - ((-a) / b);
}

/**
 * 等长整除分块，枚举固定分母 x 下 floor(i/x) 相同的区间
 * 枚举范围：1 <= x <= i <= n，不包含商为 0 的区间
 * 每个块 [l,r] 内 floor(i/x) 恒等于 k
 * 复杂度：单个 x 为 O(n/x)，总计 O(n log n)（调和级数）
 */
void enumerate(int n) {
    for (int x = 1; x <= n; ++x) {  // 固定分母 x
        for (int l = x; l <= n; l += x) {
            int r = min(n, l + x - 1), k = l / x;
            // [l, r] 内 floor(i / x) == k
        }
    }
}