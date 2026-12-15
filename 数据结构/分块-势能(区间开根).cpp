#include <bits/stdc++.h>
using namespace std;

struct blockDecomposition {
    int n, B, m;                            // n: array length; B: block size; m: block number
    vector<long long> a;                    // a: maintained array without lazy tags
    vector<long long> sum;                  // sum: sum of a in each block without lazy tags
    vector<char> done;                      // done: is true when range max <=1
    long long isqrt(long long x) {
        unsigned long long y = sqrt((double)x), v = x;
        while ((y + 1) * (y + 1) <= v) ++y;
        while (y * y > v) --y;
        return y;
    }
    blockDecomposition(const vector<long long>& nums) {
        n = nums.size();
        B = sqrt(n) + 1;
        m = (n + B - 1) / B;
        a = nums;
        sum.assign(m, 0);
        done.assign(m, 0);
        for (int i = 0; i < n; ++i) {
            int id = i / B;
            sum[id] += a[i];
        }
        active.resize(m);
        for (int i = 0; i < m; ++i) rebuild(i);
    }
    void rebuild(int b) {
        int cnt = 0;
        for (int i = b * B; i < end(b); ++i) cnt += a[i] > 1;
        active[b] = cnt;
        done[b] = !cnt;
    }
    void apply(int i) { apply_point(i / B, i); }
    void sqt(int l, int r) {
        for (int b = l / B, last = r / B; b <= last; ++b) {
            if (done[b]) continue;
            int low = max(l, b * B), high = min(r + 1, end(b));
            for (int i = low; i < high; ++i) apply_point(b, i);
        }
    }
    long long query(int l, int r) {
        long long res = 0;
        for (int b = l / B, last = r / B; b <= last; ++b) {
            int low = max(l, b * B), high = min(r + 1, end(b));
            if (low == b * B && high == end(b)) res += sum[b];
            else for (int i = low; i < high; ++i) res += a[i];
        }
        return res;
    }
private:
    vector<int> active;
    int end(int b) const { return b * B + min(B, n - b * B); }
    void apply_point(int b, int i) {
        if (a[i] <= 1) return;
        long long v = isqrt(a[i]);
        sum[b] -= a[i] - v;
        a[i] = v;
        if (v <= 1) done[b] = --active[b] == 0;
    }
};
