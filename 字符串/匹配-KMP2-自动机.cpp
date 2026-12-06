#include <bits/stdc++.h>
using namespace std;

/**
 * KMP 的 pi 数组
 */
vector<int> getPi(const string& s) {
    int n = s.size();
    vector<int> pi(n);
    for (int i = 1, j = 0; i < n; ++i) {
        while (j && s[i] != s[j]) j = pi[j - 1];
        if (s[i] == s[j]) ++j;
        pi[i] = j;
    }
    return pi;
}

/**
 * KMP 前缀匹配数组
 *
 * 功能：
 * kmpMatch(s, p)：计算字符串 s 的每个前缀与模式串 p 的匹配长度
 * match[i]：s[0..i] 的后缀与 p 的前缀相等的最大长度
 * match[i] = p.size() 表示存在以 i 为结尾的完整匹配
 *
 * 状态转移：
 * k 表示当前已经匹配的字符个数，c 表示新加入的字符
 * 若已经完整匹配 p，则先沿 pi 回退至最长相等真前后缀
 * 若 c != p[k]，则沿 pi[k - 1] 不断回退
 * 若 c == p[k]，则匹配长度增加 1
 * 将更新后的匹配长度记录至 match[i]
 *
 * 复杂度：O(n + m)，n = s.size()，m = p.size()
 */
vector<int> kmpMatch(const string& s, const string& p) {
    int n = s.size(), m = p.size();
    auto pi = getPi(p);  // 模式串 p 的 pi 数组
    vector<int> match(n);
    // 不变量：k = 当前已经匹配的字符个数；加入 c 后，下一个可以匹配的即为 p[k]
    for (int i = 0, k = 0; i < n; ++i) {
        if (k == m) k = pi[k - 1];
        while (k && s[i] != p[k]) k = pi[k - 1];
        if (s[i] == p[k]) ++k;
        match[i] = k;
    }
    return match;
}

/**
 * KMP 自动机（英文字母）
 *
 * 功能：KMPAutomaton(p)：预处理模式串 p 的正向与反向匹配状态转移，如下：
 * 
 * 1. go[x][k]：当前匹配长度为 k，加入字符 'a' + x 后的新匹配长度
 * 2. pre[x][k]：加入字符 'a' + x 后，能够到达状态 k 的所有来源状态
 * 
 * 其中 k 表示当前字符串的后缀与 p 的前缀相等的最大长度，k = 0 表示尚未匹配，k = m 表示完整匹配。
 * go 维护所有 0 <= k < m 的来源状态，允许转移至 m，pre 仅维护 0 <= k < m 的合法目标状态。
 *
 * 使用可见 ./动态规划/子串DP-禁止匹配.cpp
 * 
 * 复杂度：保证对于任意字符 x，有 sum(pre[x][k].size()) <= m；因此总复杂度为 O(26m)
 */
struct KMPAutomaton {
    array<vector<int>, 26> go;
    array<vector<vector<int>>, 26> pre;
    KMPAutomaton(const string& p) {
        int m = p.size();
        auto pi = getPi(p);
        for (int x = 0; x < 26; ++x) {
            char c = 'a' + x;  // 注意大写改成 'A'
            go[x].resize(m);
            pre[x].resize(m);
            for (int k = 0; k < m; ++k) {
                if (c == p[k]) go[x][k] = k + 1;
                else if (k) go[x][k] = go[x][pi[k - 1]];
                else go[x][k] = 0;
                if (go[x][k] < m) pre[x][go[x][k]].push_back(k);
            }
        }
    }
};