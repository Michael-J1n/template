#include <bits/stdc++.h>
using namespace std;

/**
 * 单调栈求 上一个/下一个 更大值/更小值 的模板
 * 复杂度 O(n)
 * 
 * 注意：传入数组为 0-based，规定 prv 不存在返回 -1，nxt 不存在返回 n；返回值均为下标
 * 如果需要的是类似上一个 >= 的值这样，将 while 循环的等号判断去掉即可，变为单调大于/小于。
 */

// pg[i] = previous index j such that a[j] > a[i]
vector<int> preGt(const vector<int>& a) {
    int n = a.size();
    vector<int> res(n);
    for (int i = 0; i < n; ++i) {
        int p = i - 1;
        while (p >= 0 && a[p] <= a[i]) p = res[p];
        res[i] = p;
    }
    return res;
}

// pl[i] = previous index j such that a[j] < a[i]
vector<int> preLs(const vector<int>& a) {
    int n = a.size();
    vector<int> res(n);
    for (int i = 0; i < n; ++i) {
        int p = i - 1;
        while (p >= 0 && a[p] >= a[i]) p = res[p];
        res[i] = p;
    }
    return res;
}

// ng[i] = next index j such that a[j] > a[i]
vector<int> nxtGt(const vector<int>& a) {
    int n = a.size();
    vector<int> res(n);
    for (int i = n - 1; i >= 0; --i) {
        int p = i + 1;
        while (p < n && a[p] <= a[i]) p = res[p];
        res[i] = p;
    }
    return res;
}

// nl[i] = next index j such that a[j] < a[i]
vector<int> nxtLs(const vector<int>& a) {
    int n = a.size();
    vector<int> res(n);
    for (int i = n - 1; i >= 0; --i) {
        int p = i + 1;
        while (p < n && a[p] >= a[i]) p = res[p];
        res[i] = p;
    }
    return res;
}

/**
 * 例题：LC 1793，求子数组最大分数；(i,j) 的分数是 min(nums[i~j] * (j-i+1))，且需要满足 i<=k<=j，k是给定的下标
 * 
 * 对于固定且非负的最小值，取能覆盖 k 的最大宽度；两端至第一个小于它的位置为止。
 * 从 k 向两侧扩展，总是先加入较大的邻居，O(n) 时间、O(1) 额外空间。
 */
int maximumScore(vector<int>& nums, int k) {
    int n = nums.size(), l = k, r = k, mn = nums[k];
    long long res = mn;
    while (mn > 0 && (l || r + 1 < n)) {
        if (l && (r + 1 == n || nums[l - 1] >= nums[r + 1])) mn = min(mn, nums[--l]);
        else mn = min(mn, nums[++r]);
        res = max(res, 1LL * mn * (r - l + 1));
    }
    return int(res);
}