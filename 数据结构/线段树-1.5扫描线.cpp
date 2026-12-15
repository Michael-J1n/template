#include <bits/stdc++.h>
using namespace std;

/**
 * 线段树扫描线：矩形面积并
 *
 * rect = {x1, y1, x2, y2}  代表矩形的左下角，右上角坐标
 * 注意由于是连续段长，线段树下标 i 表示离散化后的 y 小段 [ys[i], ys[i + 1])
 * 前置条件：每个矩形满足 x1<=x2、y1<=y2
 * 
 * 复杂度：O(n + k log(k+1)) 时间、O(n) 空间，k 为非退化矩形数
 */
struct Event {
    // 横坐标：x；纵坐标范围：[y1,y2]；事件：v=1 代表边进入，v=-1 代表边出去
    int x, y1, y2, v;
    bool operator<(const Event& e) const {
        if (x != e.x) return x < e.x;
        return v > e.v;
    }
};
struct ScanSegTree {
    // 线段树节点 [l, r] 表示 y 轴值域区间 [ys[l], ys[r+1])
    // 值域区间 [y1, y2) 对应线段树节点 [l, r]，其中 l=lowerbound(ys,y1), r=lowerbound(ys,y2)-1
    int n;
    vector<int> cnt;        // 当前节点被多少个区间修改操作完整覆盖；类似于懒标记（但不用 pushdown）
    vector<long long> len;  // 当前节点区间内，覆盖区间的并集长度
    vector<int>& ys;
    ScanSegTree(int _n, vector<int>& _ys) : n(_n), ys(_ys) {
        cnt.assign(2 * bit_ceil(size_t(n)), 0);
        len.assign(2 * bit_ceil(size_t(n)), 0);
    }
    void pushup(int u, int l, int r) {
        if (cnt[u]) len[u] = 1LL * ys[r + 1] - ys[l];  // 被某个区间完整覆盖了，因此并集长度就是区间长度；否则递归下去计算
        else if (l == r) len[u] = 0;
        else len[u] = len[u << 1] + len[u << 1 | 1];
    }
    void add(int u, int l, int r, int ql, int qr, int v) {
        if (ql <= l && r <= qr) {
            cnt[u] += v;
            pushup(u, l, r);
            return;
        }
        int mid = (l + r) >> 1;
        if (ql <= mid) add(u << 1, l, mid, ql, qr, v);
        if (qr > mid) add(u << 1 | 1, mid + 1, r, ql, qr, v);
        pushup(u, l, r);
    }
    void add(int l, int r, int v) {
        if (l > r) return;
        add(1, 0, n - 1, l, r, v);
    }
    long long query() {
        return len[1];
    }
};
long long scanLine(vector<array<int, 4>>& rects) {
    vector<int> ys;
    ys.reserve(rects.size() * 2);
    for (const auto& [x1, y1, x2, y2] : rects) {
        if (x1 == x2 || y1 == y2) continue;
        ys.push_back(y1);
        ys.push_back(y2);
    }
    if (ys.empty()) return 0;
    vector<Event> evs;
    evs.reserve(ys.size());
    sort(ys.begin(), ys.end());
    ys.erase(unique(ys.begin(), ys.end()), ys.end());
    for (const auto& [x1, y1, x2, y2] : rects) {
        if (x1 == x2 || y1 == y2) continue;
        int l = lower_bound(ys.begin(), ys.end(), y1) - ys.begin();
        int r = lower_bound(ys.begin(), ys.end(), y2) - ys.begin();
        evs.push_back({x1, l, r, 1});
        evs.push_back({x2, l, r, -1});
    }
    ScanSegTree tr(ys.size() - 1, ys);
    sort(evs.begin(), evs.end(), [](const Event& a, const Event& b) { return a.x < b.x; });
    long long res = 0;
    int lastx = evs[0].x;
    for (size_t i = 0; i < evs.size();) {
        int x = evs[i].x;
        // 在 [lastx, x) 内，活跃矩形集合不变。
        res += tr.query() * (1LL * x - lastx);
        do {
            const auto& e = evs[i++];
            tr.add(e.y1, e.y2 - 1, e.v);
        } while (i < evs.size() && evs[i].x == x);
        lastx = x;
    }
    return res;
}
