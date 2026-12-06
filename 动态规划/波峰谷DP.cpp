#include <bits/stdc++.h>
using namespace std;

/**
 * DOWN: 前一个元素 > 当前元素
 * FLAT: 前一个元素 = 当前元素
 * UP:   前一个元素 < 当前元素
 * NONE: 只有一个元素，尚未形成边
 */
enum { DOWN, FLAT, UP, NONE };
int cmp(int x, int y) {
    if (x < y) return UP;
    if (x > y) return DOWN;
    return FLAT;
}

/**
 * 值域 WaveDP
 * 母题：CF 1067A - Array Without Local Maximums
 * 题意：将 -1 填为 [1,V] 中的整数，统计不存在局部严格波峰的方案数，
 *       且首元素不大于第二个元素，尾元素不大于倒数第二个元素。
 * 参数：a 为原数组，V 为值域上界
 * 返回：合法数组方案数
 * 复杂度：时间 O(nV)，空间 O(V)
 */
long long waveDP_value(const vector<int>& a, int V = 200) {
    int n = a.size();
    const int mod = 998244353;
    // dp[i][x][p] = 处理完 [0,i]，当前位置取值为 x，最后一条边方向为 p，且此前限制均满足的方案数
    // 滚动数组：f 为上一层，g 为当前层
    // 状态转移：dp[i-1][y][p] -> dp[i][x][q]
    // 转移时可以按照前后缀和优化时间复杂度
    auto check = [&](int p, int q) -> bool {
        // p 为旧边方向，q 为新边方向，返回该转移是否合法
        if (p == UP && q == DOWN) return false; // 禁止波峰
        return true;
    };
    vector<array<long long, 4>> f(V + 2), g(V + 2);
    vector<array<long long, 4>> pre(V + 2), suf(V + 2);
    for (int x = 1; x <= V; x++) {
        if (a[0] == -1 || a[0] == x) f[x][NONE] = 1;
    }
    for (int i = 1; i < n; i++) {
        for (int p = 0; p < 4; p++) {
            for (int x = 1; x <= V; x++) pre[x][p] = (pre[x - 1][p] + f[x][p]) % mod;
            for (int x = V; x >= 1; x--) suf[x][p] = (suf[x + 1][p] + f[x][p]) % mod;
        }
        for (int x = 1; x <= V; x++) {
            g[x].fill(0);
            if (a[i] != -1 && a[i] != x) continue; // 当前取值限制（若没有可删除）
            for (int p = 0; p < 4; p++) {
                for (int q = 0; q < 3; q++) {
                    if (i == 1 && q == DOWN) continue; // 首元素限制（若没有可删除）
                    if (!check(p, q)) continue;
                    long long v = 0;
                    if (q == UP) v = pre[x - 1][p]; // 所有 y < x
                    if (q == FLAT) v = f[x][p]; // 所有 y == x
                    if (q == DOWN) v = suf[x + 1][p]; // 所有 y > x
                    g[x][q] = (g[x][q] + v) % mod;
                }
            }
        }
        f.swap(g);
    }
    long long res = 0;
    for (int x = 1; x <= V; x++) {
        for (int p = 0; p < 4; p++) {
            if (p == UP) continue; // 尾元素限制
            res = (res + f[x][p]) % mod;
        }
    }
    return res;
}
// 值域 WaveDP 修改方法：
// 1. 修改当前位置取值限制，决定 x 是否合法。
// 2. 修改 check(p,q)，决定允许哪些波峰波谷。
// 3. 根据题意修改首元素、尾元素限制。
// 4. 最大化元素和：累加改为 max，前后缀和改为前后缀 max，
//    初始贡献为 x，转移贡献为 v+x，不可达状态初始化为负无穷。
// 5. 最小化修改代价：累加改为 min，前后缀和改为前后缀 min，
//    转移时加上修改当前位置的代价，不可达状态初始化为正无穷。
// 6. 若转移代价额外依赖具体的 y，不能直接使用上述前后缀优化，
//    可退回枚举 y，并令 q=cmp(y,x)，复杂度 O(nV^2)。

/**
 * 固定数组 WaveDP
 * 母题：LC 978 - Longest Turbulent Subarray
 *       LC 376 - Wiggle Subsequence
 * 题意：求相邻大小关系严格交替升降的最长子数组或子序列
 * 参数：a 为原数组，subseq 为是否允许不连续
 * 返回：最长合法序列长度
 * 复杂度：子数组 O(n)，子序列 O(n^2)，空间 O(n)
 */
int waveDP_fixed(const vector<int>& a, bool subseq = false) {
    int n = a.size();
    // f[i][p] = 以 a[i] 结尾，最后一条边方向为 p 的最长合法子数组或子序列长度
    // 转移：f[j][p] -> f[i][q]
    auto check = [&](int p, int q) -> bool {
        // p 为旧边方向，q 为新边方向，返回该转移是否合法
        if (q == FLAT || p == q) return false; // 严格交替升降
        return true;
    };
    vector<array<int, 4>> f(n);
    int res = 0;
    for (int i = 0; i < n; i++) {
        f[i][NONE] = 1; // 从当前位置重新开始
        for (int j = (subseq ? 0 : max(0, i - 1)); j < i; j++) {
            int q = cmp(a[j], a[i]);
            for (int p = 0; p < 4; p++) {
                if (f[j][p] == 0) continue; // 不可达状态
                if (!check(p, q)) continue;
                f[i][q] = max(f[i][q], f[j][p] + 1);
            }
        }
        for (int p = 0; p < 4; p++)
            res = max(res, f[i][p]);
    }
    return res;
}
// 固定数组 WaveDP 修改方法：
// 1. subseq=false：连续子数组，只从 i-1 转移。
// 2. subseq=true：任意子序列，从所有 j<i 转移。
// 3. 修改 check(p,q)，决定允许哪些波峰波谷。
// 4. 最大化元素和：初始贡献和新增贡献均改为 a[i]，
//    DP 改用 long long，不可达状态初始化为负无穷。
// 5. 统计方案数：max 改为累加，答案也改为累加。
// 6. 必须从首元素开始：仅在 i==0 时初始化 NONE。
// 7. 必须以尾元素结束：仅统计 f[n-1]。
// 8. LC 376 本身还可以进一步优化至 O(n)。

/**
 * 两个模板共用的状态转移规则
 *
 * p：旧边方向，q：新边方向
 * 加入新元素时，确定上一个元素的波峰波谷性质。
 * check(p,q) 只负责判断局部转移是否合法，首尾限制单独处理。
 *
 * 严格波峰：p == UP && q == DOWN
 * 严格波谷：p == DOWN && q == UP
 *
 * 常见局部限制（直接修改 check 函数中的排除条件）：
 * 禁止严格波峰：if (p == UP && q == DOWN) return false;
 * 禁止严格波谷：if (p == DOWN && q == UP) return false;
 * 严格交替升降：if (q == FLAT || p == q) return false;
 * 禁止连续上升：if (p == UP && q == UP) return false;
 * 禁止连续下降：if (p == DOWN && q == DOWN) return false;
 * 单调不减：    if (q == DOWN) return false;
 * 单调不增：    if (q == UP) return false;
 *
 * 全局非严格山形（先不减后不增）：
 * 将 p 的语义改为最后一次非持平的方向。
 * check 中：if (p == DOWN && q == UP) return false;
 * 转移时：int s = (q == FLAT ? p : q);
 * 转移目标由 q 改为 s。
 *
 * 全局严格山形（必须先严格上升，再严格下降）：
 * p 仍为最后一条边的方向，但限制初始方向和最终方向。
 * check 中：
 * if (q == FLAT) return false;
 * if (p == NONE && q != UP) return false;
 * if (p == DOWN && q == UP) return false;
 * 最终只统计 p == DOWN 的状态。
 *
 * 全局谷形：
 * 将上述山形中的 UP 和 DOWN 互换。
 *
 * 统计恰好 k 个波峰或波谷：
 * 增加计数维度 k，其他状态语义不变。
 * int nk = k + (p == UP && q == DOWN); // 波峰数量
 * int nk = k + (p == DOWN && q == UP); // 波谷数量
 *
 * 多阶段严格升降（如 LC 3640，严格上升-下降-上升）：
 * 将 p 改为当前所处的阶段编号，初始阶段为 0。
 * const vector<int> dir = {UP, DOWN, UP};
 * 此时可以将 check 改为返回新阶段编号的函数：
 * auto check = [&](int p, int q) -> int {
 *     if (p > 0 && q == dir[p - 1]) return p;
 *     if (p < dir.size() && q == dir[p]) return p + 1;
 *     return -1;
 * };
 * 转移时：
 * int s = check(p, q);
 * if (s == -1) continue;
 * 转移至阶段 s，最终只统计 p == dir.size() 的状态。
 * 阶段数量为 dir.size()+1，相邻阶段方向必须不同。
 *
 * 核心区别：
 * 局部波峰波谷：维护最后一条边的方向，FLAT 覆盖旧方向。
 * 全局山形谷形：维护最后一次非持平的方向，FLAT 保留旧方向。
 * 多阶段升降：维护当前阶段编号。
 */