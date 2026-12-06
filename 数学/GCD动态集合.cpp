#include <bits/stdc++.h>
using namespace std;

/**
 * 原理：
 * 维护动态集合 S，给定 v,d，希望查询 S 中元素 x 的个数使得 gcd(x, v) == d.
 * 
 * 记 x=yd,v=bd. gcd(x,v)=gcd(yd,bd)=d ==> gcd(y,b)=1.
 * 由 GCD 容斥，count(gcd(y,b)=1) = sum_i mu[i] * count(i|gcd(y,b))
 * 由于 b 是定值，gcd(y,b)|b，因此 i 一定是 b 的因数。上式可改写为 sum_{t|b} mu[t] * count(t|gcd(y,b)).
 * 结合条件 t|b, t|gcd(y,b)，有 t|y=x/d <=> t*d|x，因此又可写为 sum_{t|b} mu[t] * count(t*d|x) = sum_{t|b} mu[t] * cnt[t*d]（由于要 x 是 t*d 的倍数）
 * 因此可以枚举因数在 logV 时间内做到。
 */

const int MX = 1e6 + 5;
int prim[MX], cnt = 0;
int lpf[MX], nxt[MX];
void init() {
    for (int i = 2; i < MX; ++i) {
        if (!lpf[i]) prim[++cnt] = i, lpf[i] = i, nxt[i] = 1;
        for (int j = 1; j <= cnt && 1LL * i * prim[j] < MX; ++j) {
            int p = prim[j], x = i * p;
            lpf[x] = p;
            if (p == lpf[i]) {
                nxt[x] = nxt[i];
                break;
            }
            nxt[x] = i;
        }
    }
}

/**
 * GCD 动态容斥（multiset 语义）
 * frq[x] = x 的出现次数
 * cnt[t] = 集合中 t 的倍数个数
 *
 * 前置要求：使用前调用 init()；要求 1 <= x,v,d <= mx < MX。
 * 注意缓冲区 ds[256] 按照 MX=1e6+5 的大小，若 MX 更大（2e6/1e7）开 ds[512].
 * 
 * 支持操作：
 * 1. gcdSet(mxv)：值域为 [0,mxv]，构造集合
 * 2. add(x), del(x)：插入/删除一次 x 的出现
 * 3. query(x,d)：查询集合中满足 gcd(x,v)==d 的 x 个数
 * 4. count(x)：求集合中 x 的出现次数
 * 5. count_div(x)：求集合中 x 的因数（包括 x）的出现次数
 * 6. count_mul(x)：求集合中 x 的倍数（包含 x）的出现次数
 * 7. size()：求集合大小
 * 
 * 复杂度：
 * 构造 O(V)，动态增删查均 O(sqrtV)
 */
struct gcdSet {
    int sz;
    vector<int> frq, cnt;
    int ds[256], last = 0, dsz = 0;
    gcdSet(int mx = MX - 1) : sz(0), frq(mx + 1), cnt(mx + 1) {}
    template<int delta> void upd(int x) {
        int* c = cnt.data();
        if (x == last) {
            int len = dsz;
            for (int i = 0; i < len; ++i) c[ds[i]] += delta;
            return;
        }
        int len = 1;
        last = x, ds[0] = 1, c[1] += delta;
        while (x > 1) {
            int p = lpf[x], sz = len, pw = 1;
            do {
                x /= p, pw *= p;
                for (int i = 0; i < sz; ++i) {
                    int t = ds[i] * pw;
                    ds[len++] = t, c[t] += delta;
                }
            } while (x > 1 && lpf[x] == p);
        }
        dsz = len;
    }
    void add(int x) { ++frq[x], ++sz, upd<1>(x); }
    bool del(int x) {
        if (!frq[x]) return false;
        --frq[x], --sz, upd<-1>(x);
        return true;
    }
    long long query(int v, int d) const {
        if (v % d) return 0;
        long long res = cnt[d];
        if (!res) return 0;
        int qs[128], len = 1;
        qs[0] = d;
        for (int m = v / d; m > 1; m = nxt[m]) {
            int p = lpf[m], sz = len;
            for (int i = 0; i < sz; ++i) {
                int t = -qs[i] * p;
                qs[len++] = t;
                if (t > 0) res += cnt[t];
                else res -= cnt[-t];
            }
        }
        return res;
    }
    int count(int x) const { return frq[x]; }
    int count_div(int x) const {
        int ds[256], len = 1, res = frq[1];
        ds[0] = 1;
        while (x > 1) {
            int p = lpf[x], sz = len, pw = 1;
            do {
                x /= p, pw *= p;
                for (int i = 0; i < sz; ++i) {
                    int t = ds[i] * pw;
                    ds[len++] = t, res += frq[t];
                }
            } while (x > 1 && lpf[x] == p);
        }
        return res;
    }
    int count_mul(int x) const { return cnt[x]; }
    int size() const { return sz; }
};