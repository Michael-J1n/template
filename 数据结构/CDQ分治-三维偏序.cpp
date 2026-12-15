#include <bits/stdc++.h>
using namespace std;

/** 权值 BIT */
struct ValueBIT {
    int n;
    int tot_cnt = 0;
    long long total_sum = 0;
    vector<int> xs, c;
    vector<long long> s;
    ValueBIT(vector<int>& vals) {
        xs = vals;
        sort(xs.begin(), xs.end());
        xs.erase(unique(xs.begin(), xs.end()), xs.end());
        n = xs.size();
        c.resize(n + 1);
        s.resize(n + 1);
    }
    int find(int x) { return ranges::lower_bound(xs, x) - xs.begin(); }
    void add(int x, int val) {
        int id = find(x); ++id;
        long long d = 1LL * x * val;
        tot_cnt += val, total_sum += d;
        for (int i = id; i <= n; i += i & -i) c[i] += val, s[i] += d;
    }
    pair<int, long long> pref_query(int id) {
        ++id;
        int cnt = 0;
        long long sum = 0;
        for (int i = id; i >= 1; i &= i - 1) cnt += c[i], sum += s[i];
        return {cnt, sum};
    }
    int pref_sum(int id) {
        int cnt = 0;
        for (int i = id + 1; i > 0; i &= i - 1) cnt += c[i];
        return cnt;
    }
    long long pref_value_sum(int id) {
        long long sum = 0;
        for (int i = id + 1; i > 0; i &= i - 1) sum += s[i];
        return sum;
    }
    pair<int, long long> query_le(int x) {
        int id = ranges::upper_bound(xs, x) - xs.begin() - 1;
        if (id < 0) return {0, 0};
        return pref_query(id);
    }
    pair<int, long long> query_lt(int x) {
        int id = find(x) - 1;
        if (id < 0) return {0, 0};
        return pref_query(id);
    }
    pair<int, long long> query_range(int l, int r) {
        if (l > r) return {0, 0};
        auto [cnt1, sum1] = query_le(r);
        auto [cnt2, sum2] = query_lt(l);
        return {cnt1 - cnt2, sum1 - sum2};
    }
    int count_le(int x) { return pref_sum(ranges::upper_bound(xs, x) - xs.begin() - 1); }
    int count_lt(int x) { return pref_sum(find(x) - 1); }
    int count_range(int l, int r) { return l <= r ? count_le(r) - count_lt(l) : 0; }
    int count(int x) {
        int id = find(x);
        if (id == n || xs[id] != x) return 0;
        int i = id + 1, l = i & (i - 1), cnt = c[i];
        for (int j = i - 1; j > l; j &= j - 1) cnt -= c[j];
        return cnt;
    }
    long long sum_le(int x) { return pref_value_sum(ranges::upper_bound(xs, x) - xs.begin() - 1); }
    long long sum_lt(int x) { return pref_value_sum(find(x) - 1); }
    long long sum_range(int l, int r) { return l <= r ? sum_le(r) - sum_lt(l) : 0; }
    long long sum(int x) { return 1LL * x * count(x); }
    int size() { return tot_cnt; }
    long long tot_sum() { return total_sum; }
    int kth(int k) {
        int pos = 0;
        for (int i = __lg(n); ~i; --i) {
            int nxt = pos + (1 << i);
            if (nxt <= n && c[nxt] < k) pos = nxt, k -= c[nxt];
        }
        return xs[pos];
    }
};

/**
 * CDQ 分治【离线统计三维偏序】
 * 问题：给定 n 个元素，每个元素有 (a[i],b[i],c[i]) 三个值。n<=1e5,V<=1e5. 求 f(i)={#j:a[j]<=a[i],b[j]<=b[i],c[j]<=c[i]}
 * 
 * 参数：
 * 1. [l,r] 代表要计算的区间
 * 2. solve_cdq 保证先按 (x,y,z) 排序；归并后 a 按 y 排序。tmp 是归并排序辅助数组，初始化为 a 即可。
 * 3. bit 须覆盖所有 z。只临时更新计数桶，返回时恢复原值。
 * 
 * 算法：
 * 对于 [l,r]，先计算 [l,mid] 与 [mid+1,r] 各自的贡献，再统计左边给右边的贡献。
 * 同 x 时先按 y、z 排序，保证来自右侧的遗漏贡献只可能是完全相同的点。
 * 分治时按 y 归并，并用 z 的离散编号累计左半贡献。
 *
 * 调用：solve_cdq(0, a.size() - 1, a, tmp, bit)
 * 对于一个点 (x,y,z)，其所在 node，满足条件的答案数为：node.ans + node.cnt - 1
 * 
 * 时间 O(n log n log(V+1))，空间 O(n+V)，V 为预离散的 z 值数。
 */
struct Node {
    int x, y, z;
    int cnt = 1;  // 相同的 (x,y,z) 点的重复次数
    int ans = 0;  // 满足偏序条件的左侧点总数
    bool operator<(const Node& node) const {
        return x < node.x;
    }
};
void solve_cdq(int l, int r, vector<Node>& a, vector<Node>& tmp, ValueBIT& bit) {
    if (l >= r) return;
    auto key = [](const Node& x) { return tie(x.x, x.y, x.z); };
    auto cmp = [&](const Node& x, const Node& y) { return key(x) < key(y); };
    auto first = a.begin() + l, last = a.begin() + r + 1;
    if (!is_sorted(first, last, cmp)) sort(first, last, cmp);

    // 完全相同的点若尚未聚合，先记录右侧重合点的贡献。
    int same = 0;
    for (int i = r; i >= l; --i) {
        if (i == r || key(a[i]) != key(a[i + 1])) same = 0;
        a[i].ans += same;
        same += a[i].cnt;
    }
    for (int i = l; i <= r; ++i) a[i].z = bit.find(a[i].z) + 1;

    auto add = [&](int z, int v) {
        for (int i = z; i <= bit.n; i += i & -i) bit.c[i] += v;
    };
    auto count = [&](int z) {
        int res = 0;
        for (int i = z; i; i &= i - 1) res += bit.c[i];
        return res;
    };
    auto cdq = [&](auto&& self, int l, int r) -> void {
        if (l == r) return;
        int mid = l + (r - l) / 2;
        self(self, l, mid), self(self, mid + 1, r);
        // 左右内部贡献计算结束；左半 x 不大于右半 x，两半内部都按照 y 升序排序。
        int i = l, j = mid + 1, p = l;
        while (i <= mid && j <= r) {
            if (a[i].y <= a[j].y) {
                add(a[i].z, a[i].cnt);  // 加入满足第二维度要求的元素
                tmp[p++] = a[i++];
            } else {
                a[j].ans += count(a[j].z);  // 对于第三个维度进行统计
                tmp[p++] = a[j++];
            }
        }
        while (j <= r) {
            a[j].ans += count(a[j].z);
            tmp[p++] = a[j++];
        }
        for (int k = l; k < i; ++k) add(a[k].z, -a[k].cnt);  // 撤销全局 BIT 的贡献
        copy(a.begin() + i, a.begin() + mid + 1, tmp.begin() + p);
        copy(tmp.begin() + l, tmp.begin() + r + 1, a.begin() + l);  // 归并排序保证 y 按照升序
    };
    cdq(cdq, l, r);
    for (int i = l; i <= r; ++i) a[i].z = bit.xs[a[i].z - 1];
}