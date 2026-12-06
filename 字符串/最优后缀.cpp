#include <bits/stdc++.h>
using namespace std;

/**
 * 双指针字典序贪心，求最优后缀
 *
 * 功能：
 * best_suffix(s,true)：返回字典序最大后缀的起点
 * best_suffix(s,false)：返回字典序最小后缀的起点
 *
 * 复杂度：O(n) 时间，O(1) 额外空间
 */
int best_suffix(const string& s, bool mx = true) {
    int n = s.size();
    // 不变量：i < j，且 [0,j-1] 中除 i 外的所有起点均已被淘汰；全局最优后缀起点一定为 i 或位于 [j,n-1] 中
    int i = 0, j = 1;
    while (j < n) {
        int k = 0;
        while (j + k < n && s[i + k] == s[j + k]) ++k;
        int d = k + (j + k < n);
        bool win = j + k == n ? !mx : (mx ? s[i + k] < s[j + k] : s[i + k] > s[j + k]);
        if (win) i = max(j, i + d), j = i + 1;
        else j += d;
    }
    return i;
}