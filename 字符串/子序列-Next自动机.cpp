#include <bits/stdc++.h>
using namespace std;

/**
 * Next 自动机【子序列匹配】
 * 返回 nxt 数组，其中 nxt[i][c] 表示 s 中下标 >=i 的位置里，字符 c 第一次出现的位置；不存在则为 n
 * 使用时 pos 表示下一个字符允许开始匹配的位置；匹配字符 c 后令 pos=nxt[pos][c-'a']+1
 * 
 * 适用：固定字符串 s，频繁查询当前位置之后某字符第一次出现的位置；多次进行子序列匹配
 * 
 * 复杂度：预处理 O(26n)，单次跳转 O(1)
 */
vector<array<int, 26>> nextAutomaton(const string& s) {
    int n = s.size();
    vector<array<int, 26>> nxt(n + 1); nxt[n].fill(n);
    for (int i = n - 1; ~i; --i) nxt[i] = nxt[i + 1], nxt[i][s[i] - 'a'] = i;
    return nxt;
}
/**
 * Prev 自动机【反向子序列匹配】
 * 返回 prv 数组，其中 prv[i][c] 表示 s 中下标 <=i 的位置里，字符 c 最后一次出现的位置；不存在则为 -1
 * 使用时 pos 表示下一个字符允许开始匹配的位置；匹配字符 c 后令 pos=prv[pos][c-'a']-1
 *
 * 适用：固定字符串 s，频繁查询当前位置之前某字符最后一次出现的位置；多次进行反向子序列匹配
 *
 * 复杂度：预处理 O(26n)，单次跳转 O(1)
 */
vector<array<int, 26>> prevAutomaton(const string& s) {
    int n = s.size();
    vector<array<int, 26>> prv(n);
    array<int, 26> last; last.fill(-1);
    for (int i = 0; i < n; ++i) last[s[i] - 'a'] = i, prv[i] = last;
    return prv;
}
/**
 * 双向子序列匹配【模式串的前后缀分解】
 * 返回 {pre, suf}，其中两个数组的下标均对应模式串 p
 *
 * pre[i]：p[0..i-1] 匹配到 s 上的最小结束下标，不可达为 n
 * suf[i]：p[i..m-1] 匹配到 s 上的最大起始下标，不可达为 -1
 * pre[0] = -1，suf[m] = n，分别表示空前缀和空后缀
 *
 * 复杂度：O(26n + m)
 */
pair<vector<int>, vector<int>> subsequenceMatch(const string& p, const string& s) {
    int m = p.size(), n = s.size();
    auto nxt = nextAutomaton(s);
    auto prv = prevAutomaton(s);
    vector<int> pre(m + 1, n), suf(m + 1, -1);
    pre[0] = -1, suf[m] = n;
    for (int i = 0; i < m; ++i) {
        if (pre[i] == n) break;
        pre[i + 1] = nxt[pre[i] + 1][p[i] - 'a'];
    }
    for (int i = m - 1; i >= 0; --i) {
        if (suf[i + 1] <= 0) break;
        suf[i] = prv[suf[i + 1] - 1][p[i] - 'a'];
    }
    return {pre, suf};
}

/**
 * 例1：找 T 在 S 中的第一次子序列出现
 * 
 * 复杂度：O(26n + m)
 */
vector<int> findSubseq(const string& t, const string& s) {
    auto nxt = nextAutomaton(s);
    int n = s.size(), m = t.size(), id = 0;
    vector<int> res;
    for (int i = 0; i < m; ++i) {
        id = nxt[id][t[i] - 'a'];
        if (id == n) return {};
        res.emplace_back(id);
        if (i + 1 < m) ++id;
    }
    return res;
}

/**
 * 例2：判断 P 是否能通过至多 k 次字符替换成为 S 的子序列匹配
 * 
 * 状态定义：
 * dp[i][j]：将 p 的前 i 个字符匹配到 s 上，至多修改 j 次时，最后一个匹配字符在 s 中的最小下标；不可达则为 n
 *
 * 状态转移：
 * 不修改：dp[i][j] = nxt[dp[i - 1][j] + 1][p[i - 1] - 'a']
 * 修改：dp[i][j] = dp[i - 1][j - 1] + 1
 * 两种转移取最小值，仅维护 j <= min(i, k) 的状态
 *
 * 复杂度：O(26n + mk)
 */
bool matchSubsequence(const string& p, const string& s, int k) {
    int m = p.size(), n = s.size();
    if (m > n) return false;
    k = min(k, m);
    auto nxt = nextAutomaton(s);
    vector<int> dp(k + 1, n);
    dp[0] = nxt[0][p[0] - 'a'];
    if (k) dp[1] = 0;
    for (int i = 2; i <= m; ++i) {
        for (int j = min(i, k); ~j; --j) {
            int pos = n;
            if (dp[j] < n) pos = nxt[dp[j] + 1][p[i - 1] - 'a'];
            if (j && dp[j - 1] < n) pos = min(pos, dp[j - 1] + 1);
            dp[j] = pos;
        }
    }
    return dp[k] < n;
}