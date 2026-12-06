#include <bits/stdc++.h>
using namespace std;

const long long LINF = 4e18;

// Dijkstra：返回 source 到所有点的最短路距离，不可达为 LINF
vector<long long> dij(vector<vector<pair<int, int>>>& g, int source) {
    int n = g.size();
    vector<long long> dis(n, LINF); dis[source] = 0;
    priority_queue<pair<long long, int>, vector<pair<long long, int>>, greater<>> pq; pq.emplace(0, source);
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d != dis[u]) continue;
        for (auto& [v, w] : g[u]) {
            long long nd = d + w;
            if (dis[v] > nd) {
                dis[v] = nd;
                pq.emplace(nd, v);
            }
        }
    }
    return dis;
}

/**
 * 最短路必经点模板
 * 求 s 到 t 的所有最短路都会经过的点
 *
 * 条件：边权严格大于 0，点编号 0-based；有向图直接建边，无向图建双向边
 * 输出：先清空 point，再按 s 到 t 的顺序存储必经点编号，包含 s、t
 * 若 t 不可达，point 为空；若 s == t，point 只有 s
 *
 * 原理：
 * 1. 在正图从 s、反图从 t 分别跑 Dijkstra，得到 ds、dt，设 D = ds[t]
 *    点 u 在某条最短路上，当且仅当 ds[u] + dt[u] = D
 *    边 u -> v 在某条最短路上，当且仅当 ds[u] + w + dt[v] = D
 * 2. 只保留上述点和边，得到最短路 DAG；按 ds 升序就是合法拓扑序
 *    维护 cnt：从已处理点连向未处理点的边数
 *    处理 u 时，先减去 u 的入度；剩余边恰好是跨过 u 的边
 *    若 cnt == 0，说明没有最短路能绕过 u，因此 u 是必经点；再加上 u 的出度
 *
 * 复杂度：O((n + m) log(n + m))
 */
void mustPassPoint(vector<vector<pair<int, int>>>& g, int s, int t, vector<int>& point) {
    int n = g.size();
    point.clear();
    auto ds = dij(g, s);
    if (ds[t] == LINF) return;
    vector<vector<pair<int, int>>> rg(n);
    for (int u = 0; u < n; ++u) {
        for (auto& [v, w] : g[u]) rg[v].emplace_back(u, w);
    }
    auto dt = dij(rg, t);
    vector<int> seq, ind(n), out(n);
    for (int u = 0; u < n; ++u) {
        if (ds[u] == LINF || dt[u] == LINF || ds[u] + dt[u] != ds[t]) continue;
        seq.emplace_back(u);
        for (auto& [v, w] : g[u]) {
            if (dt[v] == LINF || ds[u] + w + dt[v] != ds[t]) continue;
            ++out[u]; ++ind[v];
        }
    }
    sort(seq.begin(), seq.end(), [&](int u, int v) { return ds[u] < ds[v]; });
    long long cnt = 0;
    for (int u : seq) {
        cnt -= ind[u];
        if (cnt == 0) point.emplace_back(u);
        cnt += out[u];
    }
}

/**
 * 最短路必经边模板
 * 求 s 到 t 的所有最短路都会经过的边
 *
 * 条件：边权严格大于 0，点编号 0-based；支持重边、自环
 * 输出：先清空 edge，再按 s 到 t 的顺序存储必经边的端点 {u, v}
 * 无向图建双向边，输出方向为最短路从 s 到 t 的前进方向，每条必经边只输出一次
 * 若 t 不可达或 s == t，edge 为空
 *
 * 原理：
 * 同必经点，先构造最短路 DAG，再按 ds 升序扫描
 * 边 u -> v 必经，当且仅当它在最短路 DAG 中、v 必经且 v 的入度为 1
 * pre[v] 记录入边的起点；只有入度为 1 时，pre[v] 才唯一确定这条边
 * 注意：重边需要分别计入入度，两条等长重边都在最短路 DAG 中时，都不是必经边
 *
 * 复杂度：O((n + m) log(n + m))
 */
void mustPassEdge(vector<vector<pair<int, int>>>& g, int s, int t, vector<pair<int, int>>& edge) {
    int n = g.size();
    edge.clear();
    auto ds = dij(g, s);
    if (ds[t] == LINF) return;
    vector<vector<pair<int, int>>> rg(n);
    for (int u = 0; u < n; ++u) {
        for (auto& [v, w] : g[u]) rg[v].emplace_back(u, w);
    }
    auto dt = dij(rg, t);
    vector<int> seq, ind(n), out(n), pre(n, -1);
    for (int u = 0; u < n; ++u) {
        if (ds[u] == LINF || dt[u] == LINF || ds[u] + dt[u] != ds[t]) continue;
        seq.emplace_back(u);
        for (auto& [v, w] : g[u]) {
            if (dt[v] == LINF || ds[u] + w + dt[v] != ds[t]) continue;
            ++out[u]; ++ind[v];
            pre[v] = u;
        }
    }
    sort(seq.begin(), seq.end(), [&](int u, int v) { return ds[u] < ds[v]; });
    long long cnt = 0;
    for (int u : seq) {
        cnt -= ind[u];
        if (cnt == 0 && ind[u] == 1) edge.emplace_back(pre[u], u);
        cnt += out[u];
    }
}

// 使用：
// vector<int> point;
// vector<pair<int, int>> edge;
// mustPassPoint(g, s, t, point);
// mustPassEdge(g, s, t, edge);
