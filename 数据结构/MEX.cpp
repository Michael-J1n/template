#include <bits/stdc++.h>
using namespace std;

/**
 * MEX：数组中没有出现过的最小非负数；即：mex(S) = k <=> 0,1,...,k-1 ∈ S, k !∈ S
 * 
 * 性质：
 * 1. 数组越长/加入的数越多，MEX 单调不减；即：A ⊆ B ==> mex(A) <= mex(B)
 * 2. 长为 n 的数组，其 MEX 只会在 [0,n] 之间，因此记录的大小只用开 n+1
 * 
 * 前置条件：所有输入、插入与删除的值均为非负数；erase(x) 只删除当前存在的 x
 */


// 1. 静态数组 MEX，O(n)
int mex(vector<int>& a) {
    int n = a.size();
    vector<uint64_t> seen(size_t(n) / 64 + 1);
    for (int x : a) if (x <= n) seen[x >> 6] |= uint64_t(1) << (x & 63);
    size_t i = 0;
    while (seen[i] == ~uint64_t(0)) ++i;
    return int(i * 64 + __builtin_ctzll(~seen[i]));
}

// 2. 数组 MEX 的前后缀分解，O(n)
vector<int> pre(vector<int>& a) {
    int n = a.size();
    vector<unsigned char> seen(n + 1);
    vector<int> pre(n);
    int mex = 0;
    for (int i = 0; i < n; ++i) {
        if (a[i] <= n) seen[a[i]] = 1;
        while (seen[mex]) ++mex;
        pre[i] = mex;
    }
    return pre;
}
vector<int> suf(vector<int>& a) {
    int n = a.size();
    vector<unsigned char> seen(n + 1);
    vector<int> suf(n);
    int mex = 0;
    for (int i = n - 1; ~i; --i) {
        if (a[i] <= n) seen[a[i]] = 1;
        while (seen[mex]) ++mex;
        suf[i] = mex;
    }
    return suf;
}

// 3. 动态维护多重集的 MEX：只记录 [0,n]。全部出现时返回 n+1。
// 构造、clear O(n)，insert/erase 最坏 O(log_64(n+2))，count/contains/get O(1)。
struct Mex {
    int n;
    vector<int> cnt;
    Mex(int _n) : n(_n), cnt(n + 1) { reset_unseen(); }
    void insert(int x) {
        if (x > n) return;
        if (++cnt[x] == 1) {
            flip(x);
            if (x == first) first = first_unseen();
        }
    }
    void erase(int x) {
        if (x > n) return;
        if (--cnt[x] == 0) {
            flip(x);
            first = min(first, x);
        }
    }
    int count(int x) const {
        if (x > n) return 0;
        return cnt[x];
    }
    bool contains(int x) const { return count(x) > 0; }
    void clear() {
        fill(cnt.begin(), cnt.end(), 0);
        reset_unseen();
    }
    int get() { return first; }

private:
    vector<vector<uint64_t>> unseen;
    int first = 0;

    void reset_unseen() {
        first = 0;
        size_t len = size_t(n) + 1;
        for (size_t k = 0;; ++k) {
            if (k == unseen.size()) unseen.emplace_back();
            auto& row = unseen[k];
            row.assign((len + 63) / 64, ~uint64_t(0));
            if (len % 64) row.back() = (uint64_t(1) << (len % 64)) - 1;
            if (row.size() == 1) return;
            len = row.size();
        }
    }
    void flip(int x) {
        size_t p = x;
        for (auto& row : unseen) {
            uint64_t& word = row[p >> 6];
            bool had = word != 0;
            word ^= uint64_t(1) << (p & 63);
            if (had == (word != 0)) return;
            p >>= 6;
        }
    }
    int first_unseen() const {
        if (!unseen.back()[0]) return n + 1;
        size_t p = 0;
        for (size_t i = unseen.size(); i--;) p = p * 64 + __builtin_ctzll(unseen[i][p]);
        return int(p);
    }
};

// 4. 分组 MEX 的时间戳维护
struct MexStamp {
    int n, tim = 0;
    vector<int> vis;
    MexStamp(int _n) : n(_n), vis(n + 1) {}
    int get(vector<int>& a) {
        ++tim;
        int limit = int(min(size_t(n), a.size()));
        for (int x : a) {
            if (x <= limit) vis[x] = tim;
        }
        for (int i = 0; i <= limit; ++i) {
            if (vis[i] != tim) return i;
        }
        return limit + 1;
    }
};
