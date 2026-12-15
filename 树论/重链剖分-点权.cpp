#include <bits/stdc++.h>
using namespace std;

/**
 * Heavy-Light Decomposition 树链剖分
 * 点权路径拆区间版本: 点权路径 u -> v 可以拆成 O(log n) 段 DFS 序连续区间
 *
 * 状态定义：
 * fa[u] 表示 u 的父亲; dep[u] 表示 u 的深度; sz[u] 表示 u 的子树大小
 * son[u] 表示 u 的重儿子，不存在则为 -1; top[u] 表示 u 所在重链的链顶
 * dfn[u] 表示 u 在线性 DFS 序中的位置; rev[i] 表示 DFS 序位置 i 对应的原树节点
 *
 * 操作：
 * path(u,v)：返回路径 u -> v 拆成的若干个 DFS 序区间 [l,r]
 * subtree(u)：返回子树 u 对应的 DFS 序区间 [l,r]
 * to_seq(a)：把原树点权 a[u] 转成 DFS 序点权 b[dfn[u]]
 *
 * 复杂度：
 * 建立树链剖分 O(n)，其余查询 O(logn)
 *
 * 注意：
 * 如果路径信息不满足交换律，需要额外维护方向，不能直接随便合并这些区间
 */
struct HLD {
    int n, timer;
    vector<int> fa, dep, sz, son, top, dfn, rev;
    HLD() {}
    HLD(vector<vector<int>>& g, int root = 0) {
        n = g.size(), timer = 0;
        fa.assign(n, -1), dep.assign(n, 0), sz.assign(n, 1), son.assign(n, -1), top.assign(n, 0), dfn.assign(n, 0), rev.assign(n, 0);
        dfs1(g, root, -1), dfs2(g, root, root);
    }
    void dfs1(vector<vector<int>>& g, int u, int p) {
        int len = 1;
        rev[0] = u, fa[u] = p;
        for (int i = 0; i < len; ++i) {
            int x = rev[i];
            sz[x] = 1, son[x] = -1;
            for (auto& v : g[x]) {
                if (v == fa[x]) continue;
                fa[v] = x, dep[v] = dep[x] + 1, rev[len++] = v;
            }
        }
        for (int i = len - 1; i > 0; --i) {
            int x = rev[i], f = fa[x];
            sz[f] += sz[x];
            if (son[f] == -1 || sz[x] >= sz[son[f]]) son[f] = x;
        }
    }
    void dfs2(vector<vector<int>>& g, int u, int t) {
        int sp = n;
        rev[--sp] = u;
        while (sp < n) {
            int x = rev[sp++], tp = x == u ? t : x;
            for (; x != -1; x = son[x]) {
                top[x] = tp, dfn[x] = timer, rev[timer] = x, ++timer;
                for (int i = g[x].size() - 1; ~i; --i) {
                    int v = g[x][i];
                    if (v == fa[x] || v == son[x]) continue;
                    rev[--sp] = v;
                }
            }
        }
    }
    vector<pair<int, int>> path(int u, int v) {
        vector<pair<int, int>> res;
        while (top[u] != top[v]) {
            if (dep[top[u]] < dep[top[v]]) swap(u, v);
            res.push_back({dfn[top[u]], dfn[u]});  // chain top[u] --> u is consecutive range in dfn order
            u = fa[top[u]];
        }
        if (dep[u] > dep[v]) swap(u, v);
        res.push_back({dfn[u], dfn[v]});
        return res;
    }
    pair<int, int> subtree(int u) { return {dfn[u], dfn[u] + sz[u] - 1}; }
    vector<int> to_seq(vector<int>& a) {
        vector<int> b(n);
        for (int i = 0; i < n; ++i) b[dfn[i]] = a[i];
        return b;
    }
};

/**
 * 示例用法：
 * 
 * HLD hld(g);
 * vi b = hld.to_seq(a);
 * SegTree<int> tr(b);
 * 
 * for (queries):
 *  if ("update", pos, val):
 *      tr.set(hld.dfn[pos], val);
 *  if ("query", x, y):
 *      auto vec = hld.path(x, y);
 *      int tot = 0;
 *      for (auto& [l, r] : vec) tot += tr.query(l, r);
 */