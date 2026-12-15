#include <bits/stdc++.h>
using namespace std;

/**
 * 动态维护数据中位数
 * 
 * small 是左半边，大根堆，large 是右半边，小根堆
 * small.top == 左中位数，large.top == 右中位数
 * 不带删除，保证：sz1 == sz2 或 sz1 == sz2 + 1
 * distance_sum()：所有元素到左中位数的绝对距离和
 * 
 * 插入 O(log n)；中位数与 distance_sum 查询 O(1)
 * 前置条件：median_l / median_r / distance_sum 只在结构非空时调用
 */
template <class T>
struct DualHeap {
    priority_queue<T> small;
    priority_queue<T, vector<T>, greater<T>> large;
    long long sum1 = 0, sum2 = 0;
    int sz1 = 0, sz2 = 0;
    void adjust() {
        while (sz1 < sz2) {
            T x = large.top(); large.pop();
            change(sum2, x, true), change(sum1, x, false);
            --sz2, ++sz1;
            small.push(x);
        }
        while (sz1 > sz2 + 1) {
            T x = small.top(); small.pop();
            change(sum1, x, true), change(sum2, x, false);
            --sz1, ++sz2;
            large.push(x);
        }
    }
    void emplace(T x) {
        if (sz1 == sz2 ? (large.empty() || x <= large.top()) : x < small.top()) {
            small.push(x);
            change(sum1, x, false);
            ++sz1;
        } else {
            large.push(x);
            change(sum2, x, false);
            ++sz2;
        }
        adjust();
    }
    int size() { return sz1 + sz2; }
    T median_l() { return small.top(); }
    T median_r() { return sz1 == sz2 ? large.top() : small.top(); }
    long long distance_sum() {
        long long mid = small.top();
        return (long long)((unsigned long long)mid * (sz1 - sz2) - sum1 + sum2);
    }
private:
    static void change(long long& s, T x, bool subtract) {
        if constexpr (is_integral_v<T>) {
            auto d = (unsigned long long)x;
            s = (long long)(s + (subtract ? 0ULL - d : d));
        } else {
            if (subtract) s -= x;
            else s += x;
        }
    }
};
