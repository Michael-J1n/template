#include <bits/stdc++.h>
using namespace std;

/**
 * 带权并查集；维护倍数关系
 * val[x] * w[x] = val[find(x)]
 *
 * unite(x, y, wt) 代表 val[x] * wt = val[y]（加入 x--(wt)->y 边）
 * dis(x, y) 返回 x -> y 的距离（val[x] * dis(x, y) = val[y]）
 * dis(x) 返回 x -> root 的距离
 *
 * 要求维护的倍数关系非 0
 */
struct WeightedUFS {
    vector<int> pa, sz;
    vector<double> w;
    int cc;
    WeightedUFS(int n) {
        cc = n;
        pa.resize(n), sz.resize(n), w.resize(n);
        for (int i = 0; i < n; ++i) pa[i] = i, sz[i] = 1, w[i] = 1;
    }
    int find(int x) {
        if (pa[x] == x) return x;
        int p = pa[x];
        pa[x] = find(p);
        w[x] *= w[p];
        return pa[x];
    }
    bool unite(int x, int y, double wt) {
        int px = find(x), py = find(y);
        if (px == py) {
            double ratio = w[x] / w[y];
            return ratio == wt || abs(ratio - wt) < 1e-9 * max(abs(ratio), abs(wt));
        }
        bool reverse = sz[px] > sz[py];
        double product = w[y] * wt;
        double d;
        if (abs(product) >= numeric_limits<double>::min() &&
            abs(product) <= numeric_limits<double>::max()) {
            d = reverse ? w[x] / product : product / w[x];
        } else {
            // 先合并指数，避免中间乘积的溢出或下溢。
            int ex, ey, ew;
            double mx = frexp(w[x], &ex), my = frexp(w[y], &ey), mw = frexp(wt, &ew);
            int e = ey + ew - ex;
            d = reverse ? ldexp(mx / (my * mw), -e) : ldexp((my * mw) / mx, e);
        }
        --cc;
        if (reverse) swap(px, py);
        pa[px] = py;
        w[px] = d;
        sz[py] += sz[px];
        return true;
    }
    bool check(int x, int y) {
        return find(x) == find(y);
    }
    double dis(int x, int y) {
        int px = find(x), py = find(y);
        assert(px == py);
        return w[x] / w[y];
    }
    double dis(int x) {
        find(x);
        return w[x];
    }
    int size(int x) {
        return sz[find(x)];
    }
};
