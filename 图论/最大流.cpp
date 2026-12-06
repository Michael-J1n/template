#include <bits/stdc++.h>
using namespace std;

/**
 * Dinic 最大流
 *
 * edges 存原图有向边 {u, v, cap, flow}，调用前无需初始化 flow；n：传入的节点总数
 * maxFlow(n, edges, s, t) 返回从源点 s 到汇点 t 的最大流，并将每条原边实际流量写入 flow
 *
 * 最大流最小割定理：MaxFlow = MinCut；即图上的最大流 = 图的最大边割
 * 蒙日定理：最小边割大小 = 最大边不相交路径数，最小内部点割大小 = 最大内部点不相交路径数
 * 点割转边割：拆点；将点拆为 in,out；in->out 容量为 1，若原图有 u->v 则拆为 out(u)->in(v)，容量为 INF；这样求出的最大流即为最小点割。
 *           但此时源点要取 out(s)，汇点取 in(t)，避免删除起点终点。最终答案若为 INF，说明不存在合法点割，例如 s 与 t 直接相邻。
 *           注：一般可以把 u -> {2*u,2*u+1} 作为 in(u) 和 out(u)
 * 
 * 最大流结束后，从 s 沿剩余容量 > 0 的残量边能到达的点构成最小割 S 集
 *
 * 复杂度：O(n^2 m)
 */
struct Edge {
    // 边 u -w-> v 的边割：{u, v, w, 0}
    int u, v;
    long long cap, flow;
};
long long maxFlow(int n, vector<Edge>& edges, int s, int t) {
    int m = edges.size();
    vector<int> off(n + 1), adj(2 * m), cur(n), level(n), q;
    q.reserve(n);
    for (auto& e : edges) {
        e.flow = 0;
        ++off[e.u + 1], ++off[e.v + 1];
    }
    partial_sum(off.begin(), off.end(), off.begin());
    copy_n(off.begin(), n, cur.begin());
    for (int i = 0; i < m; ++i) {
        adj[cur[edges[i].u]++] = i << 1;
        adj[cur[edges[i].v]++] = i << 1 | 1;
    }
    auto to = [&](int x) -> int {
        auto& e = edges[x >> 1];
        return x & 1 ? e.u : e.v;
    };
    auto cap = [&](int x) -> long long {
        auto& e = edges[x >> 1];
        return x & 1 ? e.flow : e.cap - e.flow;
    };
    auto bfs = [&]() -> bool {
        fill(level.begin(), level.end(), -1);
        level[s] = 0;
        q.clear(), q.emplace_back(s);
        for (int i = 0; i < (int)q.size(); ++i) {
            int u = q[i];
            for (int j = off[u]; j < off[u + 1]; ++j) {
                int x = adj[j], v = to(x);
                if (level[v] != -1 || !cap(x)) continue;
                level[v] = level[u] + 1;
                if (v == t) return true;
                q.emplace_back(v);
            }
        }
        return false;
    };
    auto dfs = [&]() -> long long {
        q.clear();
        int u = s;
        while (u != t) {
            int& i = cur[u];
            while (i < off[u + 1] && (level[to(adj[i])] != level[u] + 1 || !cap(adj[i]))) ++i;
            if (i == off[u + 1]) {
                level[u] = -1;
                if (q.empty()) return 0;
                u = to(q.back() ^ 1);
                q.pop_back();
                ++cur[u];
            } else {
                q.emplace_back(adj[i]);
                u = to(adj[i]);
            }
        }
        long long f = LLONG_MAX;
        for (int x : q) f = min(f, cap(x));
        for (int x : q) edges[x >> 1].flow += x & 1 ? -f : f;
        return f;
    };
    long long res = 0;
    while (bfs()) {
        copy_n(off.begin(), n, cur.begin());
        long long f;
        while ((f = dfs())) res += f;
    }
    return res;
}