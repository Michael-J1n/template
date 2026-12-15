#include <bits/stdc++.h>
using namespace std;

template<class T>
struct BIT {
    int n;
    vector<long long> c;  // c[i] = sum of nums[i-lowbit(i)...i-1]
    BIT(int _n) : n(_n) {
        c.resize(n + 1);
    }
    BIT(vector<T>& a) : n(a.size()) {
        c.resize(n + 1);
        for (int i = 1; i <= n; ++i) {
            if constexpr (is_integral_v<T>)
                c[i] = static_cast<long long>(static_cast<unsigned long long>(c[i]) + a[i - 1]);
            else c[i] += a[i - 1];
            int j = i + (i & -i);
            if (j <= n) c[j] = static_cast<long long>(static_cast<unsigned long long>(c[j]) + c[i]);
        }
    }
    void add(int id, T val) {
        ++id;
        for (int i = id; i <= n; i += i & -i) {
            if constexpr (is_integral_v<T>) c[i] = static_cast<long long>(static_cast<unsigned long long>(c[i]) + val);
            else c[i] += val;
        }
    }
    void set(int id, T val) {
        if constexpr (is_integral_v<T>) {
            unsigned long long d = 1ULL * val - get(id);
            for (int i = id + 1; i <= n; i += i & -i) c[i] = static_cast<long long>(c[i] + d);
        } else add(id, val - get(id));
    }
    long long pref_sum(int id) {
        ++id;
        unsigned long long sum = 0;
        for (int i = id; i >= 1; i &= i - 1) sum += c[i];
        return static_cast<long long>(sum);
    }
    long long range_sum(int l, int r) {
        if (l > r) return 0;
        return static_cast<long long>(static_cast<unsigned long long>(pref_sum(r)) - (l ? pref_sum(l - 1) : 0));
    }
    long long get(int id) {
        int i = id + 1, l = i & (i - 1);
        unsigned long long sum = c[i];
        for (int j = i - 1; j > l; j &= j - 1) sum -= c[j];
        return static_cast<long long>(sum);
    }
    int kth(long long k) {
        int pos = 0;
        for (int i = __lg(n); ~i; --i) {
            int nxt = pos + (1 << i);
            if (nxt <= n && c[nxt] < k) pos = nxt, k -= c[nxt];
        }
        // return pos - 1;  // 最大下标使得前缀和 < k
        return pos;         // 最小下标使得前缀和 >= k
    }
};

/**
 * 整体二分 / Parallel Binary Search【求多个对象第一次满足条件的操作时刻】
 *
 * 下标约定：对象、位置、操作均 0-based，答案域为闭区间 [l, r]。可额外令 q 表示“所有操作结束后仍未满足”。
 * 以洛谷【P3527】为例，m 个点属于 n 个国家，每个国家有阈值。每次事件为区间加，求每个城市在最少多少次事件后满足阈值。由于需要动态区间加，使用树状数组作为外部维护的数据结构。
 *
 * 状态定义：
 * solve(l, r, ids) 表示 ids 中所有对象的答案均落在 [l,r]。调用 solve(0, events.size(), all_ids)，末项为全部操作后仍未满足。
 * need[id] 表示经过操作 [0, l - 1] 后，对象 id 距离满足条件还缺少的贡献。
 *
 * 适用：每个对象都要二分答案求解，因此可以全局对于所有对象整体二分；例如本题，或区间kth：每个区间都要对值域二分，因此可以整体对值域二分并对查询分类（例：P3332【https://www.luogu.com.cn/record/298997850】）
 * 注意：递归到后半区间的一定要保留前半区间的事件的影响，通过扣减剩余需求实现。
 * 事件增量非负，m 是位置数，q 是事件数。
 * 时间 O(((m+q) log(m+1)+n) log(q+1))，额外空间 O(m+n+log(q+1))。
 */
int n, m;
vector<int> ans, need;    // ans[i]=j代表第i个国家在操作j之后i满足，need[i]=第i个国家阈值（会跟随递归过程动态修改）
vector<vector<int>> pos;  // pos[i]=第i个国家管辖的下标列表
struct Event {            // 事件：区间 [L,R] 加 x
    int l, r;
    long long x;
};
vector<Event> events;
BIT<int> bit(0);
/** ids 中的所有元素答案在 [l, r] 中 */
void solve(int l, int r, vector<int>& ids) {
    if (ids.empty()) return;
    auto order = ids;
    // 【修改：事件处理与事件删除逻辑】apply 的 undo 决定施加还是撤销。
    auto apply = [&](const Event& e, bool undo) {
        // 事件是 ll，差分桶的人工抵消使用同位宽位型。
        unsigned long long x = undo ? 0ULL - e.x : e.x;
        auto add = [&](int p, unsigned long long d) {
            for (int i = p + 1; i <= bit.n; i += i & -i) bit.c[i] = static_cast<long long>(bit.c[i] + d);
        };
        if (e.l > e.r) {
            add(0, x);
            if (e.l == e.r + 1) return;
        }
        add(e.l, x);
        if (e.r + 1 < m) add(e.r + 1, 0ULL - x);
    };
    auto dfs = [&](auto&& self, int l, int r, int first, int last) -> void {
        if (first == last) return;
        if (l == r) {
            for (int i = first; i < last; ++i) ans[order[i]] = l;
            return;
        }
        int mid = l + (r - l) / 2;
        // 将前一半事件全部应用。
        for (int i = l; i <= mid; ++i) apply(events[i], false);
        // 已满足的对象进入左半；未满足的对象扣掉前半段贡献后进入右半。【修改：元素满足逻辑】
        int i = first, cut = last;
        while (i < cut) {
            int id = order[i];
            long long left = need[id];
            for (int p : pos[id]) {
                long long w = bit.pref_sum(p);
                if (w >= left) {
                    left = 0;
                    break;
                }
                left -= w;
            }
            if (left <= 0) ++i;
            else {
                need[id] = int(left);
                swap(order[i], order[--cut]);
            }
        }
        // 撤销所有前一半事件的影响，再进行递归。
        for (int j = l; j <= mid; ++j) apply(events[j], true);
        self(self, l, mid, first, cut), self(self, mid + 1, r, cut, last);
    };
    dfs(dfs, l, r, 0, int(order.size()));
}