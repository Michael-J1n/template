#include <bits/stdc++.h>
using namespace std;

const int INF = 0x3f3f3f3f;

/**
 * 换根 DP
 * 解决树上不定根统计问题，且贡献不可撤销（如果排除儿子是可撤销贡献，建议用前一份换根dp模板，常数小很多）
 * 
 * 此模板以求树上每个点偏心距为例（到最远点的边数）。注意 max 是不可撤销贡献。
 * 易知 res[u] = 1+max(dp[v],up[u])；注意这里 mx 的单位元是 -1：如果四周都没有点，1+(-1)=0 没有继续扩展的边了
 * 
 * 状态定义：
 * dp[u] = 以 0 为总树根时，从 u 看 u 子树这一块的状态（包含 u 的贡献）
 * up[u] = 从 fa[u] 看 u 子树外这一块的状态         （不包含 u 的贡献）
 * res[u] = 以 u 作为总树根时的答案
 * 
 * 第二次 dp 时，对于 u 的每个邻居 g[u][i]：
 * 若 g[u][i] == fa，则 val[i] 表示从 fa 看 u 子树外这一块的状态；若 g[u][i] == v，则 val[i] 表示从 v 看 v 子树这一块的状态
 * 再做前后缀分解：pre[i] = val[0..i]；suf[i] = val[i..m-1]
 *
 * 复杂度：O(n)（但时空常数大）
 * 
 * 注意：
 * 1. up[u] 和 dp[v] 是同一层语义，都是从邻居那一侧看某个连通块的状态；n=1 时需要特判
 * 2. 计算 up[u] 的时候，有时需要特判当 father[u]=-1 的情况
 * 3. 初始化都用类似 INF/-INF 代表空贡献（而不是 0！）
 * 4. 当前节点自身贡献代表：完全不考虑任何邻居，仅保留节点 u 自身时，这个连通块的 DP 状态是什么
 */
vector<int> rerootDP(vector<vector<int>>& g) {
    int n = g.size();
    if (n == 1) {
        return {0};
    }
    vector<int> dp(n, -INF);
    auto dfs = [&](this auto&& dfs, int u, int fa) -> void {
        // init dp[u]
        int sf = 0;     // // 当前节点自身贡献（不考虑任何邻居的 DP 状态）；允许为 -INF（即 u 本身不能带来贡献）
        int mx = -INF;  // 空贡献；由子节点来更新
        for (auto& v : g[u]) {
            if (v == fa) continue;
            dfs(v, u);
            // dp[u] <-- dp[v]
            mx = max(mx, dp[v]);
        }
        dp[u] = sf;
        if (mx != -INF) dp[u] = max(dp[u], mx + 1);  // 邻居可以带来贡献时，跨边转移
    }; dfs(0, -1);
    vector<int> up(n, -INF), res(n, -INF);
    auto reroot = [&](this auto&& reroot, int u, int fa) -> void {
        int m = g[u].size();
        int sf = 0;  // 当前节点自身贡献（不考虑任何邻居的 DP 状态）；允许为 -INF（即 u 本身不能带来贡献）
        vector<int> val(m), pre(m), suf(m);  // val[i] = i 方向邻居的贡献；pre,suf 为 val 定义在按照题目的邻居合并要求上的前后缀分解
        for (int i = 0; i < m; ++i) {
            int v = g[u][i];
            val[i] = v == fa ? up[u] : dp[v];
        }
        pre[0] = val[0]; for (int i = 1; i < m; ++i) pre[i] = max(pre[i - 1], val[i]);
        suf[m - 1] = val[m - 1]; for (int i = m - 2; ~i; --i) suf[i] = max(suf[i + 1], val[i]);
        // res[u]：u 自身贡献 + 所有邻居的合并贡献
        res[u] = sf;
        int mx = pre[m - 1];
        if (mx != -INF) res[u] = max(res[u], mx + 1);
        // up[v]：u 自身贡献 + 除 v 以外的所有邻居的合并贡献
        for (int i = 0; i < m; ++i) {
            int v = g[u][i];
            if (v == fa) continue;
            up[v] = sf;
            int mx = max(i ? pre[i - 1] : -INF, i + 1 < m ? suf[i + 1] : -INF);
            if (mx != -INF) up[v] = max(up[v], mx + 1);
            reroot(v, u);
        }
    }; reroot(0, -1);
    return res;
}