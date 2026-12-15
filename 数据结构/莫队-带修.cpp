#include <bits/stdc++.h>
using namespace std;

/**
 * 带修莫队
 *
 * 状态定义：
 * Event(op, l, r, id)：op = 0 表示修改 a[l] = r；op = 1 表示查询 [l, r]，答案放到 res[id]
 * a[i]：当前时间下位置 i 的值
 * T：当前已经执行了前 T 次修改
 *
 * 转移：
 * add / del 维护元素进入 / 离开区间 [L, R]
 * change 在修改前后的值之间交换，前进和回退共用。
 *
 * 复杂度：
 * 块长 B 取接近 max(n/sqrt(q), (u n²/q)^(1/3)) 的二次幂。
 * M = ceil(n/B)，端点和时间移动总计 O(qB + nM + uM²)，u 为修改数，q 为查询数。
 * 预处理 O((n+u) log(n+u) + q log q)，空间 O(n+q+u)。
 *
 * 注意：
 * 1. evs 按题目原顺序传入
 * 2. 查询 id 必须为 0, 1,..., querySize - 1（！！！）
 * 3. 默认维护区间不同数个数，改题时只改 cnt / cur / add / del 的逻辑即可
 * 4. 如果查询等和特定值有关，修改 Event 多一维 x 即可，但是传进来务必一起加入离散化！！
 * 5. 前置条件：原数组非空；修改位置合法；查询满足 0<=l<=r<n，且查询 id 合法并互不重复
 */
struct Event {
    int op, l, r, id;   // modify: {0, p, v, 0}; query: {1, l, r, id}
};
vector<int> moAlgorithmWithModify(vector<int>& orig_a, vector<Event>& evs) {
    int n = orig_a.size(), u = 0, q = 0;
    for (auto& e : evs) {
        if (e.op == 0) ++u;
        else ++q;
    }
    if (!q) return {};

    vector<int> a(n);
    vector<pair<int, int>> ms;
    vector<Event> qs;
    ms.reserve(u), qs.reserve(q);
    int tot;
    {
        vector<int> xs;
        xs.reserve(size_t(n) + u);
        xs.assign(orig_a.begin(), orig_a.end());
        for (auto& e : evs) if (e.op == 0) xs.push_back(e.r);
        sort(xs.begin(), xs.end()); xs.erase(unique(xs.begin(), xs.end()), xs.end());
        tot = xs.size();
        auto find = [&](int x) -> int { return lower_bound(xs.begin(), xs.end(), x) - xs.begin(); };
        for (int i = 0; i < n; ++i) a[i] = find(orig_a[i]);
        for (auto& e : evs) {
            if (e.op == 0) ms.emplace_back(e.l, find(e.r));
            else qs.push_back({int(ms.size()), e.l, e.r, e.id});
        }
    }
    // 对查询分块；蛇形排序
    double B = clamp(max(n / sqrt(double(q)), cbrt(1.0 * u * n * n / q)), 1.0, double(n));
    int k = __lg(unsigned(B));
    if (B > (1u << k) * sqrt(2.0)) ++k;
    ranges::sort(qs, [&](const Event& x, const Event& y) {
        int bx = x.l >> k, by = y.l >> k;
        if (bx != by) return bx < by;
        if (!u) return (bx & 1) ? x.r > y.r : x.r < y.r;
        int rx = x.r >> k, ry = y.r >> k;
        if (rx != ry) return (bx & 1) ? rx > ry : rx < ry;
        return ((bx ^ rx) & 1) ? x.op > y.op : x.op < y.op;
    });

    /* ------------------ 核心部分：单点维护 ---------------- */
    vector<int> cnt(tot);                   // 频率统计桶
    vector<int> res(q);                     // 询问对应的答案
    int cur = 0;                            // 维护当前答案
    int L = qs.front().l, R = L - 1;                      // 当前区间左右端点
    auto add = [&](int i) -> void {         // 下标为 i 的元素进入查询区间
        int x = a[i];
        if (cnt[x] == 0) ++cur;
        ++cnt[x];
    };
    auto del = [&](int i) -> void {         // 下标为 i 的元素离开查询区间
        int x = a[i];
        --cnt[x];
        if (cnt[x] == 0) --cur;
    };

    auto change = [&](int t) {
        auto& [p, v] = ms[t];
        bool inside = L <= p && p <= R;
        if (inside) del(p);
        swap(a[p], v);
        if (inside) add(p);
    };
    // 先移到新旧区间的交集，再修改时间和补齐新区间。
    int T = 0;
    for (auto [t, l, r, id] : qs) {
        if (l > R || r < L) {
            while (L <= R) del(L++);
            L = l, R = l - 1;
        } else {
            while (L < l) del(L++);
            while (R > r) del(R--);
        }
        while (T < t) change(T++);
        while (T > t) change(--T);
        while (L > l) add(--L);
        while (R < r) add(++R);
        res[id] = cur;
    }
    return res;
}
