#include <bits/stdc++.h>
using namespace std;

/**
 * 求一颗树的重心
 * 
 * 重心：u 为重心即为 删去 u 后最大的连通块大小最小，即 每个连通块大小<=n/2
 * 性质：
 * 1. 最多有两个重心，且如果有两个则他们一定相邻
 * 2. 树的重心与选取哪个点为根无关
 * 
 * 求法：对于每个节点看 max(n-sz[u], sz[v1],...sz[vk]) 什么时候到达最小值
 * 
 * 复杂度：O(n)
 */
vector<int> treeCentroid(vector<vector<int>>& g) {
    int n = g.size(), best = n;
    vector<int> sz(n);
    vector<int> res;
    auto dfs = [&](this auto&& dfs, int u, int fa) -> void {
        sz[u] = 1;
        int mx = 0;
        for (auto& v : g[u]) {
            if (v == fa) continue;
            dfs(v, u);
            sz[u] += sz[v];
            mx = max(mx, sz[v]);
        }
        mx = max(mx, n - sz[u]);
        if (mx < best) best = mx, res = {u};
        else if (mx == best) res.emplace_back(u);
    };
    dfs(0, -1);
    return res;
}

/**
 * 求一棵树上每个点为子树根时的子树重心
 * 
 * 维护每个点的重儿子 hson. 在求子树 u 的重心时，记其重儿子为 v=hson[u]. 若 sz[v]*2<=sz[u]，那么把 u 去掉后满足条件，u 自己是重心。
 * 否则，关键性质是：重心一定在 v 子树重心 cent[v] 与 v 的链上。由于从 v 到 u 等价于把 cent[v] 之外的部分（外部）的大小增加了，因此重心一定不会更低；
 * 而对于更高的旁支上的点，假设他是 cent[u]，那么由于之前他在 cent[v] 之外的部分，切掉后有部分 <=sz[v]/2，现在接入更大的部分考虑那部分的补集一定比 sz[u]/2 大，矛盾。
 * 因此每次要么是 v 为重心，要么可以在重链上不断跳跃。而个点只有一条边贡献给重链，重链总和是 O(n) 的，所以一直跳跃后复杂度依然是 O(n) 的。
 * 
 * 复杂度：O(n)
 */
vector<int> getCentroids(vector<vector<int>>& g, vector<int>& pa, int rt = 0) {
    int n = g.size();
    vector<int> sz(n), hson(n, -1), cent(n);  // sz[u]=子树u大小，hson[u]=u的重儿子，cent[u]=子树u重心
    auto dfs = [&](this auto&& dfs, int u, int fa) -> void {
        sz[u] = 1;
        for (auto& v : g[u]) if (v != fa) {
            dfs(v, u);
            sz[u] += sz[v];
            if (hson[u] == -1 || sz[v] > sz[hson[u]]) hson[u] = v;
        }
        if (hson[u] == -1 || sz[hson[u]] * 2 <= sz[u]) {
            cent[u] = u;
            return;
        }
        int cur = cent[hson[u]];
        while (sz[cur] * 2 < sz[u]) cur = pa[cur];
        cent[u] = cur;
    }; dfs(rt, -1);
    return cent;
}