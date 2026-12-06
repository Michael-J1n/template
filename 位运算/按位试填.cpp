#include <bits/stdc++.h>
using namespace std;

/**
 * 从高位到低位贪心试填答案
 * 常用于：对于构造最大答案的贪心；从高到低位判定答案是否能够包含当前位；如果能包含，就一直包含并检查下面的位。由于高位贡献一定比所有低位加起来大，所以不会反悔，满足贪心最优性。
 * 模板以：选择 k 个数使得按位与最大 为例（典型题：最大化与和，即为可以通过最多进行 k 次操作 / 选出 k 个数，最大化操作后/选出数的 AND 和；或：最小化或和）
 * 
 * 需要修改 check(mask)：
 * check(mask) 返回 true，表示当前答案可以包含 mask 的所有 1 位；
 * check(mask) 返回 false，表示当前这些 1 位不能同时保留。
 * 
 * 适用条件：check(mask) 要有类似单调性。也就是 mask 可行时，mask 的子集也可行。这样才能从高位到低位贪心确定最大答案。
 * 
 * 复杂度：设 check 的复杂度为 O(T)，则总时间复杂度为 O(31 * T) (若为LL范围则为63)
 */
int bitTry(const vector<int>& a, int k) {
    auto check = [&](int mask) -> bool {
        // 检查需要构成的目标为 mask 时，是否存在合法方案。不用考虑之前 res 选出来的合法方案的形状，这里是独立判定的。
        // check(mask) 需要满足的单调性：可行的 mask，删掉任意一些 1，仍然可行；不可行的 mask，继续增加 1，仍然不可行。
        // 这里需要检查是否可以选出 k 个数使得按位与包含 mask; 每个数独立, 统计总个数 cnt 即可.
        int cnt = 0;
        for (auto& x : a) {
            if ((x & mask) == mask) ++cnt;
        }
        return cnt >= k;
    };
    // 不变量:
    // res: 已经确定保留的 1 位组成的掩码. 这些位已经验证可以同时成立.
    // cur: 本轮尝试保留的 1 位组成的掩码. 在 res 的基础上, 额外要求当前第 b 位为 1.
    // check(mask): 判断答案能否同时包含 mask 中的所有 1 位.
    int res = 0;
    for (int b = 30; ~b; --b) {
        int cur = res | (1 << b);  // 当前位尝试加入答案
        if (check(cur)) res = cur;
    }
    return res;
}

/**
 * long long 版本
 */
long long bitTry(const vector<long long>& a, int k) {
    auto check = [&](long long mask) -> bool {
        // 检查需要构成的目标为 mask 时，是否存在合法方案，使得 mask 的所有 1 位均包含于答案
        // 记当前构造出的答案为 ans，形成与和为 mask 中的每个元素为 a[i]，那么等价于 ans & mask == mask, a[i] & mask == mask
        // 除了考虑包含等式，还可以拆位考虑：mask 中为 1 的位要求每一个元素的这一位都是 1.
    };
    long long res = 0;
    for (int b = 62; ~b; --b) {
        long long cur = res | (1LL << b);
        if (check(cur)) res = cur;
    }
    return res;
}

/**
 * 最小值版本：
 * 最小化某个量，先将答案置为全 1，高到低判定某一位是否能置零
 */
long long bitTryMin(const vector<long long>& a, int k) {
    auto check = [&](long long mask) -> bool {
        // 检查是否存在合法方案，使得答案的所有 1 位均包含于 mask：(ans & mask) == ans
        // 或拆为考虑：mask 中为 0 的位要求每一个元素这一位都是 0.
    };
    long long res = LLONG_MAX;  // 或最高位为 B，long long res = 1LL << B;
    for (int b = 62; ~b; --b) {
        long long cur = res ^ (1LL << b);
        if (check(cur)) res = cur;
    }
    return res;
}