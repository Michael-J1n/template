#include <bits/stdc++.h>
using namespace std;

/**
 * 求一颗树的中心
 * 中心是指到其他节点距离最大值最小的一个点，即一个根使得树的高度最小
 * 
 * 性质：中心就是树上直径的中心点
 * 
 * 结论：
 * 一棵奇直径的树有一个中心，偶直径有两个
 * 形象的理解即为树最中心的点，可以使用剥洋葱法将外层的点顺序剥掉后剩下的即为中心
 */
vector<int> treeCenter(vector<vector<int>>& g) {
    int n = g.size(), left = n;
    if (n == 1) return {0};
    vector<int> deg(n);
    for (int i = 0; i < n; ++i) deg[i] = g[i].size();
    queue<int> q;
    for (int i = 0; i < n; ++i) {
        if (deg[i] == 1) q.emplace(i);
    }
    while (left > 2) {
        int cursz = q.size();
        left -= cursz;
        while (cursz--) {
            int u = q.front(); q.pop();
            for (auto& v : g[u]) {
                --deg[v];
                if (deg[v] == 1) q.emplace(v);
            }
        }
    }
    vector<int> res;
    while (!q.empty()) res.emplace_back(q.front()), q.pop();
    return res;
}


/**
 * 求正权树的点中心和半径
 * 
 * 返回 {center, radius}
 * center：使其到树中最远点距离最小的顶点
 * radius：center 到树中最远点的距离
 * 
 * 复杂度 O(n)
 */
pair<int, long long> treeCenterW(vector<vector<pair<int, int>>>& g) {
    int n = g.size();
    vector<long long> dis(n);
    auto get = [&](int s) -> int {
        fill(dis.begin(), dis.end(), -1); dis[s] = 0;
        auto dfs = [&](this auto&& dfs, int u, int p) -> void {
            for (auto& [v, w] : g[u]) {
                if (v == p) continue;
                dis[v] = dis[u] + w;
                dfs(v, u);
            }
        };
        dfs(s, -1);
        int x = s;
        for (int i = 0; i < n; ++i) {
            if (dis[i] > dis[x]) x = i;
        }
        return x;
    };
    int a = get(0);
    int b = get(a);
    vector<long long> da = dis;
    get(b);
    vector<long long> db = dis;
    int center = 0;
    for (int i = 1; i < n; ++i) {
        if (max(da[i], db[i]) < max(da[center], db[center])) center = i;
    }
    return {center, max(da[center], db[center])};
}

/**
 * 求一棵树上每个点为子树根时的子树中心（保留更靠近子树根的那个）
 * 
 * 类似子树重心，这里把重链改为长链，O(n) 求出
 * 关键性质：子树中心一定在 u 向下直径端点叶子向上走 d[u] / 2 条边的位置，等价于从 cent[lson[u]] 向上移动直到 h[cur] >= d[u]/2
 */
vector<int> getCenters(vector<vector<int>>& g, vector<int>& pa, int rt = 0) {
    int n = g.size();
    vector<int> h(n), d(n), lson(n, -1), cent(n);  // h[u]=子树u高度，d[u]=子树u直径，lson[u]=u的长儿子，cent[u]=子树u中心
    auto dfs = [&](this auto&& dfs, int u, int fa) -> void {
        int a = 0, b = 0;  // 从 u 向下的最长链，次长链
        for (auto& v : g[u]) if (v != fa) {
            dfs(v, u);
            d[u] = max(d[u], d[v]);
            int x = h[v] + 1;
            if (x > a) b = a, a = x, lson[u] = v;
            else if (x > b) b = x;
        }
        h[u] = a, d[u] = max(d[u], a + b);
        if (lson[u] == -1) {
            cent[u] = u;
            return;
        }
        int cur = cent[lson[u]];
        while (h[cur] * 2 < d[u]) cur = pa[cur];
        cent[u] = cur;  // 若 d[u] 为奇数，另一个更远的中心为 lson[cur]
    }; dfs(rt, -1);
    return cent;
}