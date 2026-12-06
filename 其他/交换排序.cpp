#include <bits/stdc++.h>
using namespace std;

/**
 * 任意交换升序排序，原地修改 a，返回 {i, j} 操作序列（0-based）
 * 交换次数：n - c（c 为置换环数量），元素互异时最优
 * 时间：O(n log n)
 */
vector<pair<int, int>> sort_swaps(vector<int>& a) {
    int n = a.size();
    vector<pair<int, int>> b(n);
    for (int i = 0; i < n; ++i) b[i] = {a[i], i};
    sort(b.begin(), b.end());
    vector<int> p(n);
    for (int i = 0; i < n; ++i) p[b[i].second] = i;
    vector<pair<int, int>> ops;
    for (int i = 0; i < n; ++i) {
        while (p[i] != i) {
            int j = p[i];
            swap(a[i], a[j]), swap(p[i], p[j]);
            ops.emplace_back(i, j);
        }
    }
    return ops;
}

/**
 * 相邻交换升序排序，原地修改 a，返回 {i, j} 操作序列（0-based）
 * 交换次数：inv(a)（逆序对数量），始终最优；注意 inv(a)<=n*(n-1)/2=O(n^2)
 * 时间：O(n^2)
 */
vector<pair<int, int>> sort_adj_swaps(vector<int>& a) {
    int n = a.size();
    vector<pair<int, int>> ops;
    for (int i = 0; i < n; ++i) {
        for (int j = i; j > 0 && a[j - 1] > a[j]; --j) {
            swap(a[j - 1], a[j]);
            ops.emplace_back(j - 1, j);
        }
    }
    return ops;
}