#include <bits/stdc++.h>
using namespace std;

/**
 * 反悔贪心：做决策时，把所有值存在一个堆中
 * 1. 先全部选上，违反要求时撤销掉一个历史最差选择
 * 2. 先一个都不选，违反要求时选择一个历史最佳选择
 * 前提：当前若违反要求，就不能继续了（否则可能后续值可以补上，这就需要DP了）
 * 
 * 模板以最少加油次数为例；先都不选，等油量没有了，再选一个之前的最大油量加入 -- 这是第二种，先不选，等违反约束后选历史最优
 * 另一个经典题：给定数组，求最多选几个数，使得任意时刻选出数之和都 >=0：先全都选，当当前和 <0 即违反条件时，把历史最差的（即最小的数）取消选择 -- 这是第一种, 先全选, 等到违反要求后删除历史最差
 */
int minRefuelStops(int target, int startFuel, vector<vector<int>>& stations) {
    stations.push_back({target, 0});
    long long curp = 0, curf = startFuel;
    priority_queue<int, vector<int>> pq;
    int res = 0;
    for (auto& s : stations) {
        int p = s[0], f = s[1];
        curf -= p - curp, curp = p;
        while (curf < 0 && !pq.empty()) {
            int x = pq.top(); pq.pop();
            curf += x;
            ++res;
        }
        if (curf < 0) return -1;
        pq.emplace(f);
    }
    return res;
}

/**
 * 识别信号:
 * 遇到以下特征时,可以优先考虑反悔贪心:
 * 1. 按照某种固定顺序处理元素
 * 2. 同时，存在关于资源，容量，时间或【**前缀合法性约束**】（非常重要！）。
 * 3. 当前无法选择某个元素，但用它替换之前的某个选择可能更优
 * 4. 撤销之前的选择不会破坏已有的合法性，且可以明确判断哪个历史选择最值得撤销
 */