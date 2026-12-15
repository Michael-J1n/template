#include <bits/stdc++.h>
using namespace std;

/**
 * Z-Function【求每个后缀与原串的 LCP】
 * 定义 z[i] = |LCP(s[i:], s)|
 *
 *【重要模型】：
 * 对于模式串在每个位置能匹配的最长长度：构造 pattern + '#' + text，求出 z-func。
 * 假设 pattern 大小为 m，那么结果数组的 z[m+1+i] 即表示 pattern 与 text[i..] 的 LCP 长度.
 * 注意 z[i] = x 代表长度为 [1,x] 的前缀都能被匹配到。x 是最大的可能长度。
 * 
 * 复杂度：O(n)
 */
vector<int> z_function(const string& s) {
    int n = s.size();
    vector<int> z(n); z[0] = n;
    // 不变量 i：当前计算的位置；[l, r]：当前右端点最远的 Z-box，满足 s[l..r] = s[0..r-l]
    for (int i = 1, l = 0, r = -1; i < n; ++i) {
        if (i <= r) {
            // s: 0 ------ j ======= r-l ...... l ------ i ======= r
            //    [------ prefix ------]        [------ Z-box -----]
            int j = i - l;
            z[i] = min(z[j], r - i + 1);
        }
        while (i + z[i] < n && s[z[i]] == s[i + z[i]]) ++z[i];
        if (i + z[i] - 1 > r) l = i, r = i + z[i] - 1;
    }
    return z;
}
/**
 * 正向 Z 匹配，求模式串 P 作为子串匹配文本串 S
 * 返回 res 数组，其中 res[i] = |LCP(p, s[i..n-1])|，即从 p[0] 和 s[i] 开始，同时向右连续匹配的最大长度。
 *
 * 复杂度：O(n + m)
 */
vector<int> zMatch(const string& p, const string& s) {
    int m = p.size();
    auto z = z_function(p + '#' + s);
    return vector<int>(z.begin() + m + 1, z.end());
}
/**
 * 反向 Z 匹配，求模式串 P 反向匹配文本串 S
 * 返回 res 数组，其中 res[i] 表示 p 与 s[0..i] 的最长公共后缀长度，即从 p[m-1] 和 s[i] 开始，同时向左连续匹配的最大长度。
 *
 * 复杂度：O(n + m)
 */
vector<int> reverseZMatch(const string& p, const string& s) {
    int m = p.size();
    string rp(p.rbegin(), p.rend()), rs(s.rbegin(), s.rend());
    auto z = z_function(rp + '#' + rs);
    vector<int> res(z.begin() + m + 1, z.end());
    reverse(res.begin(), res.end());
    return res;
}
/**
 * 双向 Z 匹配，返回 {pre, suf}，其中两个数组的下标均对应文本串 s
 *
 *【重要不变量】：
 * pre[i]：从 p[0] 和 s[i] 开始向右连续匹配的最大长度
 * suf[i]：从 p[m-1] 和 s[i] 开始向左连续匹配的最大长度
 *
 *【重要模型】：
 * 对于候选子串 s[l..r]，其中 r-l+1 == m：
 * - 完全匹配：pre[l] == m
 * - 若不完全匹配：第一个失配下标为 l+pre[l]，最后一个失配下标为 r-suf[r] 
 *   ==> 包含所有失配下标的最短连续区间为 [l+pre[l],r-suf[r]]，长度为 m-pre[l]-suf[r]；
 *       特别的，有 l+pre[l] > r-suf[r] 当且仅当 p 与 s[l..r] 完全匹配。
 *   推论：
 *      - 至多一个字符失配：pre[l]+suf[r] >= m-1
 *      - 所有失配均位于一个长度至多为 k 的连续区间：pre[l]+suf[r] >= m-k
 * 
 * 复杂度：O(n + m)
 */
pair<vector<int>, vector<int>> bidirectionalZMatch(const string& p, const string& s) {
    return {zMatch(p, s), reverseZMatch(p, s)};
}

/**
 * 例：求允许最多修改一个字符的情况下，模式串 P 是否可以变为文本串 S 的子串
 * 返回所有合法匹配起点 i，使得 p 与 s[i..i+m-1] 至多有一个字符不同
 *
 * 记 l：p 与当前候选子串的最长公共前缀长度，r：p 与当前候选子串的最长公共后缀长度，则合法匹配的充要条件：l+r >= m-1
 *
 * 复杂度：O(n + m)
 */
vector<int> matchSubstring(const string& p, const string& s) {
    int m = p.size(), n = s.size();
    auto z1 = z_function(p + '#' + s);
    string rp(p.rbegin(), p.rend()), rs(s.rbegin(), s.rend());
    auto z2 = z_function(rp + '#' + rs);
    // 不变量：z1[m+1+i] = 从 s[i] 与 p[0]=p.begin() 开始，同时向右匹配的最大长度；z2[n-i+1] = 从 s[i+m-1] 与 p[m-1]=p.back() 开始，同时向左匹配的最大长度。
    vector<int> res;
    for (int i = 0; i + m <= n; ++i) {
        int l = z1[m + 1 + i], r = z2[n - i + 1];
        if (l + r >= m - 1) res.push_back(i);
    }
    return res;
}