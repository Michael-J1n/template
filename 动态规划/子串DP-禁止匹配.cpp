#include <bits/stdc++.h>
using namespace std;
const int INF = 0x3f3f3f3f;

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
struct KMPAutomaton {
    array<vector<int>, 26> go;
    array<vector<vector<int>>, 26> pre;
    KMPAutomaton(const string& p) {
        int m = p.size();
        auto pi = getPi(p);
        for (int x = 0; x < 26; ++x) {
            char c = 'a' + x;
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

/**
 * 禁止子串 DP：求 s 中不包含 ban 作为连续子串的最长子序列长度
 *
 * 状态定义：dp[i][k]：考虑 s 的前 i 个字符，选出的合法子序列的后缀与 ban 的前缀相等的最大长度恰好为 k 时，所能获得的最大子序列长度
 * dp[0][0] = 0，其余状态初始化为负无穷代表不可达；k = m 表示完整匹配 ban，为非法状态
 *
 * 要注意，转移到 k 的前驱不一定是 k-1，很多情况下会破坏转移因此沿着 pi 链跳到更短的匹配情况；
 * KMP 自动机可以预处理出 pre[x][k] 为字符 x，匹配长度为 k 的前驱长度 j，使得加入字符 x 后匹配长度从 j 变为 k。
 * 
 * 状态转移：设 x = s[i - 1] - 'a'
 * 1. 不选当前字符：dp[i][k] <- dp[i - 1][k]
 * 2. 选入当前字符：枚举所有 j 属于 pre[x][k]，dp[i][k] <- dp[i - 1][j] + 1
 *
 * 复杂度：O(nm)
 */
// TODO：改成滚动数组版本 + 矩阵快速幂优化
int subseqAvoidSubstr(const string& s, const string& ban) {
    int n = s.size(), m = ban.size();
    KMPAutomaton aut(ban);
    vector<vector<int>> dp(n + 1, vector<int>(m, -INF));
    dp[0][0] = 0;
    for (int i = 1; i <= n; ++i) {
        int x = s[i - 1] - 'a';
        for (int k = 0; k < m; ++k) {
            dp[i][k] = dp[i - 1][k];
            for (int j : aut.pre[x][k]) dp[i][k] = max(dp[i][k], dp[i - 1][j] + 1);
        }
    }
    return ranges::max(dp[n]);
}