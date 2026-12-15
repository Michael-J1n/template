#include <bits/stdc++.h>
using namespace std;

/**
 * 懒删除堆，支持元素的删除操作
 * cmp 使用 less<int> 为大根堆，greater<int> 为小根堆
 * 懒删除积压达到存活规模时重新建堆，限制物理堆大小
 * 前置条件：top/pop 只在逻辑堆非空时调用；erase 只删除当前存在的元素
 * */
template <class Cmp>
struct LazyHeap {
    using ll = long long;
    priority_queue<int, vector<int>, Cmp> pq;
    unordered_map<int, int> erased;
    unordered_map<int, int> cnt;
    void prune() {
        while (!erased.empty() && !pq.empty()) {
            auto it = erased.find(pq.top());
            if (it == erased.end()) break;
            if (--it->second == 0) erased.erase(it);
            --pending;
            pq.pop();
        }
    }
    void push(int x) {
        pq.emplace(x);
        ++cnt[x];
    }
    bool erase(int x) {
        auto it = cnt.find(x);
        if (it == cnt.end() || it->second == 0) return false;
        if (--it->second == 0) cnt.erase(it);
        if (pq.top() == x) pq.pop();
        else ++erased[x], ++pending;
        compact();
        return true;
    }
    void pop() {
        prune();
        if (pq.empty()) return;
        int x = pq.top(); pq.pop();
        auto it = cnt.find(x);
        if (it != cnt.end() && --it->second == 0) cnt.erase(it);
        compact();
    }
    int top() {
        prune();
        return pq.top();
    }
    bool empty() {
        prune();
        return cnt.empty();
    }
    size_t pending = [this] {
        size_t count = 0;
        for (auto& item : erased) count += item.second;
        return count;
    }();
private:
    void compact() {
        if constexpr (is_move_assignable_v<Cmp>) {
            size_t live = pq.size() - pending;
            if (pending < live + 64) return;
            vector<int> a;
            a.reserve(live);
            for (auto [x, count] : cnt) a.insert(a.end(), count, x);
            using Queue = decltype(pq);
            struct Rebuilt : Queue {
                Rebuilt(Queue&& old, vector<int>&& live) : Queue(move(old)) {
                    this->c = move(live);
                    make_heap(this->c.begin(), this->c.end(), this->comp);
                }
            };
            pq = Rebuilt(move(pq), move(a));
            erased.clear();
            pending = 0;
        }
    }
};
