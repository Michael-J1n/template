#include <bits/stdc++.h>
using namespace std;

const int INF = 0x3f3f3f3f;

/**
 * 禁止子序列 DP
 * 以求 s 的最长子序列使得其不包含 ban 作为子序列
 *
 * 状态定义：
 * dp[i][k]：考虑 s 的前 i 个字符，选出的子序列能够匹配 ban 的最长前缀长度恰好为 k 时的最大长度
 * k = 0 表示尚未匹配任何字符，k = m 表示完整匹配 ban，为非法状态
 * dp[0][0] = 0，其余状态初始化为 -INF，表示不可达
 *
 * 状态转移：本质上是一个有关 k 的状态机；设当前字符 c = s[i - 1]，有：
 * 1. 不选 c：dp[i][k] <- dp[i - 1][k]
 * 2. 选 c，从状态 k 转移：要求 c != ban[k]，即不能完成第 k+1 次匹配：dp[i][k] <- dp[i - 1][k] + 1
 * 3. 选 c，从状态 k-1 转移：要求 k >= 1 且 c == ban[k - 1]，即恰好完成第 k 次匹配：dp[i][k] <- dp[i - 1][k - 1] + 1
 *
 * 复杂度：O(nm)
 */
// TODO：改成滚动数组版本 + 矩阵快速幂优化
int subseqAvoid(const string& s, const string& ban) {
    int n = s.size(), m = ban.size();
    vector<vector<int>> dp(n + 1, vector<int>(m, -INF));
    dp[0][0] = 0;
    for (int i = 1; i <= n; ++i) {
        char c = s[i - 1];
        for (int k = 0; k < m; ++k) {
            dp[i][k] = dp[i - 1][k];
            // 1. 从原本就匹配到 k 个转移来，要确保当前不匹配到第 k+1 个
            if (c != ban[k]) dp[i][k] = max(dp[i][k], dp[i - 1][k] + 1);
            // 2. 从原本匹配了 k-1 个转移来，要确保当前匹配到了第 k 个
            if (k && c == ban[k - 1]) dp[i][k] = max(dp[i][k], dp[i - 1][k - 1] + 1);
        }
    }
    return ranges::max(dp[n]);
}