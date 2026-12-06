#include <bits/stdc++.h>
using namespace std;

/**
 * 一维 LIS
 * 
 * 复杂度 O(nlogn)
 */
int LIS(vector<int>& a) {
    vector<int> g;
    for (auto& x : a) {
        auto it = ranges::lower_bound(g, x);
        if (it == g.end()) g.emplace_back(x);
        else *it = x;
    }
    return g.size();
}

/**
 * 经典模型：
 * 1. 河两岸各有 n 个城市，形成 n 个配对；
 *    - 求最多选几个对子使得没有配对相交？将河北岸坐标按照南岸坐标升序排序，求 LIS 长度即为答案
 *    - 扩展：求所有都选时的交点个数：将北岸坐标按照南岸坐标升序排序，求逆序对个数即为答案
 * 
 * 2. Erdos 相关（考虑每个位置给 {f[i],g[i]} 表示以 a[i] 结尾的最大 LIS 长 / 最大 LDS 长）：
 *    - Dilworth 定理：最小反链覆盖数 = 最大链长
 *    - E-S 定理：长为 nm+1 的互不相同数组成的数组一定有长为 m+1 的 LIS 或长为 n+1 的 LDS（反证考虑对于 {f[i],g[i]} 鸽笼）
 *    - E-S 定理2：对于任意互不相同的 n 个数的所有可能排列，LIS + LDS >= ceil(2sqrtn).
 *                仍然考虑 {f[i],g[i]}，每个数的对子不同，一共有 LIS*LDS 个可能情况但只有 n 个对子，因此 n <= LIS*LDS.
 *                根据 AM-GM，LIS + LDS >= 2sqrt(LIS*LDS) >= ceil(2sqrtn)；
 *                这样的下界是可达的，考虑根号分块，每块内长为 sqrtn 的 LDS，长为 0 的 LIS，有 sqrtn 块，每块间可以对 LIS+1 但 LDS 为 0（例如对于 n=9，构造 321|654|987）
                  int B=sqrt(n),m=(n+B-1)/B;
                  rep(b,m){
                    int l=b*B,r=min(n-1,(b+1)*B-1);
                    rrep(i,l,r+1)write(i+1,' ');
                  }
 */

/**
 * 二维 LIS
 * 先将第一维度升序排序；那么任意子序列第一维度都被确定
 * 考虑第二维度要升序，求 LIS 即可。为了避免同一个第一维度被选择，第二维度在 tie 的时候从大到小排列即可
 * 
 * 复杂度 O(nlogn)
 */
int LIS2D(vector<pair<int, int>>& a) {
    ranges::sort(a, [&](const auto& x, const auto& y) {
        if (x.first != y.first) return x.first < y.first;
        return x.second > y.second;
    });
    vector<int> g;
    for (auto& [_, x] : a) {
        auto it = ranges::lower_bound(g, x);
        if (it == g.end()) g.emplace_back(x);
        else *it = x;
    }
    return g.size();
}