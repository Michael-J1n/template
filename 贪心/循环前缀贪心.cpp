#include <bits/stdc++.h>
using namespace std;

/**
 * 字典序最小循环前缀
 *
 * 功能：
 * min_repeat_prefix(s)：返回无限循环后字典序最小的前缀长度
 * 若存在多个最优前缀，返回最短的一个
 * 
 * 若要求字典序最大，将不等号反转即可。
 *
 * 复杂度：O(n)
 */
int min_repeat_prefix(const string& s) {
    int n = s.size();
    int len = 1;  // len = 已经枚举过的候选解中最优解对应的参数（即前缀循环节长度）
    for (int i = 1; i < n; ++i) {
        if (s[i] > s[i % len]) break;
        if (s[i] < s[i % len]) len = i + 1;
    }
    return len;
}