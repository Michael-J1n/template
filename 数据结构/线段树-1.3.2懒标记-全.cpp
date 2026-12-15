#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using vll = vector<ll>;

/**
 * 懒标记线段树
 * 支持区间赋值、区间加、区间取反、区间查询、区间内二分
 * 
 * 懒标记定义：
 * has_set[u] = 1 表示当前区间存在待下传的区间赋值
 * set_tag[u] 表示把整个区间赋值为 set_tag[u]
 * add_tag[u] 表示把整个区间加上 add_tag[u]
 * neg_tag[u] 表示把整个区间取反一次（注意这里 neg 是 mul 只有 x-1 操作的特殊形式）
 *
 * 基本操作：
 * set(l, r, v)：把区间 [l, r] 全部赋值为 v
 * add(l, r, v)：把区间 [l, r] 全部加上 v
 * neg(l, r)：把区间 [l, r] 全部取反
 * query(l, r)：查询区间 [l, r] 的 Node
 * range_sum(l, r)：查询区间和
 * range_max(l, r)：查询区间最大值
 * range_min(l, r)：查询区间最小值
 *
 * 单点操作：
 * set(p, v)：把 a[p] 修改为 v
 * add(p, v)：把 a[p] 加上 v
 * get(p)：查询 a[p]
 *
 * 线段树上二分：
 * **注意 find_first/last 中，check(node)==false 必须代表整个区间都不可能有答案；max_right/bisect_left 必须要求随着区间扩展，check 有 TTT...FFF 的单调性**
 * 
 * find_first(l, r, check)：找 [l, r] 中 **第一个满足要求的下标**；不存在返回 n
 *      check = [&](Node node) { return node 代表的这个节点区间里面，是否至少存在一个答案位置；}。
 *      形象理解即为如果 check(node)，就在这个 node 下继续递归找；node 最后一定会递归到满足 check 条件的叶子节点
 *      
 * find_last(l, r, check): 找 [l, r] 中 **最后一个满足要求的下标**；不存在返回 -1
 *      check = [&](Node node) { return node 代表的这个节点区间里面，是否至少存在一个答案位置；}。
 *      形象理解即为如果 check(node)，就在这个 node 下继续递归找；node 最后一定会递归到满足 check 条件的叶子节点
 * 
 * bisect_right(l, r, check): 从 l 向右累计，返回 **第一个使累计区间!不合法!的位置**；全合法返回 r + 1；重载时省略 r，默认 n - 1
 *      check = [&](Node node) { return node 代表的这个累计区间，是否满足条件并可以继续向右合并；}。
 *      形象理解即为只要 check(node) 就合并这个 node 然后继续向右；node 最后一定是一个第一次不满足 check 条件的 merge 节点
 *      注意 l 开始到 返回值-1 的累计区间是合法的
 * 
 * bisect_left(l, r, check): 从 r 向左累计，返回 **第一个使累计区间!不合法!的位置**；全合法返回 l - 1；重载时省略 l，默认 0
 *      check = [&](Node node) { return node 代表的这个累计区间，是否满足条件并可以继续向左合并；}。
 *      形象理解为只要 check(node) 就合并这个 node 然后继续向左；node 最后一定是一个第一次不满足 check 条件的 merge 节点
 *      注意 l 开始到 返回值-1 的累计区间是合法的
 * 
 * 包装接口：
 * first_ge(l, r, v)：返回 [l, r] 中第一个 >= v 的位置，不存在返回 n
 * last_ge(l, r, v)：返回 [l, r] 中最后一个 >= v 的位置，不存在返回 -1
 * first_le(l, r, v)：返回 [l, r] 中第一个 <= v 的位置，不存在返回 n
 * last_le(l, r, v)：返回 [l, r] 中最后一个 <= v 的位置，不存在返回 -1
 * lower_bound_sum(l, k)：返回从 l 开始，前缀和第一次 >= k 的位置
 * lower_bound_sum(l, r, k)：返回 [l, r] 内前缀和第一次 >= k 的位置，不存在返回 r + 1
 * lower_bound_sum_rev(r, k)：返回从 r 开始向左，后缀和第一次 >= k 的位置
 * lower_bound_sum_rev(l, r, k)：返回 [l, r] 内后缀和第一次 >= k 的位置，不存在返回 l - 1
 * 注意： lower_bound_sum 依赖 check 的单调性；通常要求被搜索方向上的元素非负
 * 
 * 复杂度：
 * 建树 O(n)；修改/查询/二分 O(log n)
 * 前置条件：构造数组非空；修改、查询与搜索区间均合法且非空
 */
template<class T>
struct LazySegTree {
    static constexpr T INF = numeric_limits<T>::max() / 2;
    // -----------------------------修改开始----------------------------------
    struct Node {
        T sum, mx, mn;
    };
    Node E = {0, -INF, INF};
    Node Z = {0, 0, 0};
    Node merge(const Node& a, const Node& b) {
        Node res;
        res.sum = a.sum + b.sum;
        res.mx = max(a.mx, b.mx);
        res.mn = min(a.mn, b.mn);
        return res;
    }
    void leaf(int u, int p, T v) {
        Node& cur = tr[u];
        cur.sum = v;
        cur.mx = v;
        cur.mn = v;
    }
    // 按需要修改懒标记
    vector<T> add_tag;
    void apply_add(int u, int l, int r, T v) {
        tr[u].sum += v * (r - l + 1);
        tr[u].mx += v;
        tr[u].mn += v;
        if (has_set[u]) set_tag[u] += v;
        else add_tag[u] += v;
    }
    vector<T> set_tag; vector<char> has_set;
    void apply_set(int u, int l, int r, T v) {
        tr[u] = {v * (r - l + 1), v, v};
        set_tag[u] = v;
        add_tag[u] = 0;
        has_set[u] = 1;
        neg_tag[u] = 0;
    }
    vector<char> neg_tag;
    void apply_neg(int u) {
        tr[u].sum = -tr[u].sum;
        T nmx = -tr[u].mn, nmn = -tr[u].mx;
        tr[u].mn = nmn, tr[u].mx = nmx;
        if (has_set[u]) {
            set_tag[u] = -set_tag[u];
        } else {
            add_tag[u] = -add_tag[u], neg_tag[u] ^= 1;
        }
    }
    // -----------------------------修改结束----------------------------------
    int n;
    vector<Node> tr;
    LazySegTree() {}
    LazySegTree(int _n) : n(_n) {
        tr.assign(2 * bit_ceil(size_t(n)), Z);
        add_tag.assign(2 * bit_ceil(size_t(n)), 0);
        set_tag.assign(2 * bit_ceil(size_t(n)), 0); has_set.assign(2 * bit_ceil(size_t(n)), 0);
        neg_tag.assign(2 * bit_ceil(size_t(n)), 0);
    }
    LazySegTree(const vector<T>& a) : n(a.size()) {
        tr.assign(2 * bit_ceil(size_t(n)), E);
        add_tag.assign(2 * bit_ceil(size_t(n)), 0);
        set_tag.assign(2 * bit_ceil(size_t(n)), 0); has_set.assign(2 * bit_ceil(size_t(n)), 0);
        neg_tag.assign(2 * bit_ceil(size_t(n)), 0);
        build(1, 0, n - 1, a);
    }
    void pushup(int u) { tr[u] = merge(tr[u << 1], tr[u << 1 | 1]); }
    void pushdown(int u, int l, int r) {
        int mid = (l + r) >> 1;
        if (has_set[u]) {
            apply_set(u << 1, l, mid, set_tag[u]);
            apply_set(u << 1 | 1, mid + 1, r, set_tag[u]);
            has_set[u] = 0;
        }
        if (neg_tag[u]) {
            apply_neg(u << 1);
            apply_neg(u << 1 | 1);
            neg_tag[u] = 0;
        }
        if (add_tag[u]) {
            push_add(u << 1, l, mid, add_tag[u]);
            push_add(u << 1 | 1, mid + 1, r, add_tag[u]);
            add_tag[u] = 0;
        }
    }
    void build(int u, int l, int r, const vector<T>& a) {
        if (l == r) return leaf(u, l, a[l]);
        int mid = (l + r) >> 1;
        build(u << 1, l, mid, a);
        build(u << 1 | 1, mid + 1, r, a);
        pushup(u);
    }
    void add(int u, int l, int r, int ql, int qr, T v) {
        if (ql <= l && r <= qr) {
            apply_add(u, l, r, v);
            if (l == r) add_tag[u] = 0;
            return;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        if (ql <= mid) add(u << 1, l, mid, ql, qr, v);
        if (qr > mid) add(u << 1 | 1, mid + 1, r, ql, qr, v);
        pushup(u);
    }
    void add(int l, int r, T v) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return;
        add(1, 0, n - 1, l, r, v);
    }
    void set(int u, int l, int r, int ql, int qr, T v) {
        if (ql <= l && r <= qr) {
            apply_set(u, l, r, v);
            return;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        if (ql <= mid) set(u << 1, l, mid, ql, qr, v);
        if (qr > mid) set(u << 1 | 1, mid + 1, r, ql, qr, v);
        pushup(u);
    }
    void set(int l, int r, T v) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return;
        set(1, 0, n - 1, l, r, v);
    }
    void neg(int u, int l, int r, int ql, int qr) {
        if (ql <= l && r <= qr) {
            apply_neg(u);
            return;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        if (ql <= mid) neg(u << 1, l, mid, ql, qr);
        if (qr > mid) neg(u << 1 | 1, mid + 1, r, ql, qr);
        pushup(u);
    }
    void neg(int l, int r) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return;
        neg(1, 0, n - 1, l, r);
    }
    Node query(int u, int l, int r, int ql, int qr) {
        if (ql <= l && r <= qr) return tr[u];
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        if (qr <= mid) return query(u << 1, l, mid, ql, qr);
        if (ql > mid) return query(u << 1 | 1, mid + 1, r, ql, qr);
        return merge(query(u << 1, l, mid, ql, qr), query(u << 1 | 1, mid + 1, r, ql, qr));
    }
    Node query(int l, int r) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return E;
        return query(1, 0, n - 1, l, r);
    }
    T range_sum(int l, int r) { return query(l, r).sum; }
    T range_max(int l, int r) { return query(l, r).mx; }
    T range_min(int l, int r) { return query(l, r).mn; }
    void add(int p, T v) { add(p, p, v); }
    void set(int p, T v) { set(p, p, v); }
    T get(int p) { return query(p, p).sum; }
    vector<T> to_vec() {
        vector<T> a(n);
        if (n) collect(1, 0, n - 1, a);
        return a;
    }
    /*-----------------------------------------binary search on tree--------------------------------------------------*/
    template<class F>
    int find_first(int u, int l, int r, int ql, int qr, F check) {
        return find_first_dfs(u, l, r, ql, qr, check);
    }
    template<class F>
    int find_first(int l, int r, F check) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return n;
        return find_first_dfs(1, 0, n - 1, l, r, check);
    }
    template<class F>
    int find_last(int u, int l, int r, int ql, int qr, F check) {
        return find_last_dfs(u, l, r, ql, qr, check);
    }
    template<class F>
    int find_last(int l, int r, F check) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return -1;
        return find_last_dfs(1, 0, n - 1, l, r, check);
    }
    template<class F>
    int bisect_right(int u, int l, int r, int ql, int qr, Node& cur, F check) {
        bool empty = false;
        return bisect_right_dfs(u, l, r, ql, qr, cur, empty, check);
    }
    template<class F>
    int bisect_right(int l, F check) {
        l = max(l, 0);
        if (l >= n) return n;
        Node cur = E;
        bool empty = true;
        return bisect_right_dfs(1, 0, n - 1, l, n - 1, cur, empty, check);
    }
    template<class F>
    int bisect_right(int l, int r, F check) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return min(l, n);
        Node cur = E;
        bool empty = true;
        int res = bisect_right_dfs(1, 0, n - 1, l, r, cur, empty, check);
        return res == n ? r + 1 : res;
    }
    template<class F>
    int bisect_left(int u, int l, int r, int ql, int qr, Node& cur, F check) {
        bool empty = false;
        return bisect_left_dfs(u, l, r, ql, qr, cur, empty, check);
    }
    template<class F>
    int bisect_left(int r, F check) {
        r = min(r, n - 1);
        if (r < 0) return -1;
        Node cur = E;
        bool empty = true;
        return bisect_left_dfs(1, 0, n - 1, 0, r, cur, empty, check);
    }
    template<class F>
    int bisect_left(int l, int r, F check) {
        l = max(l, 0), r = min(r, n - 1);
        if (l > r) return r;
        Node cur = E;
        bool empty = true;
        int res = bisect_left_dfs(1, 0, n - 1, l, r, cur, empty, check);
        return res == -1 ? l - 1 : res;
    }
    int first_ge(int l, int r, T v) { return find_first(l, r, [&](auto x) { return x.mx >= v; }); }
    int last_ge(int l, int r, T v) { return find_last(l, r, [&](auto x) { return x.mx >= v; }); }
    int first_le(int l, int r, T v) { return find_first(l, r, [&](auto x) { return x.mn <= v; }); }
    int last_le(int l, int r, T v) { return find_last(l, r, [&](auto x) { return x.mn <= v; }); }
    int lower_bound_sum(int l, T k) { return bisect_right(l, [&](auto x) { return x.sum < k; }); }
    int lower_bound_sum(int l, int r, T k) { return bisect_right(l, r, [&](auto x) { return x.sum < k; }); }
    int lower_bound_sum_rev(int r, T k) { return bisect_left(r, [&](auto x) { return x.sum < k; }); }
    int lower_bound_sum_rev(int l, int r, T k) { return bisect_left(l, r, [&](auto x) { return x.sum < k; }); }
private:
    void push_add(int u, int l, int r, T v) {
        if constexpr (is_integral_v<T> && is_signed_v<T> && requires { tr[u].sum; }) {
            using P = common_type_t<T, int>;
            int len = r - l + 1;
            P product;
            if (__builtin_mul_overflow(P(v), P(len), &product)) {
                // 合并后的标记乘长度可能超界，按可表示的增量下传。
                P hi = numeric_limits<P>::max();
                T step = (v > 0 ? hi : -hi) / len;
                do {
                    apply_add(u, l, r, step);
                    v -= step;
                } while (v > 0 ? v > step : v < step);
            }
        }
        apply_add(u, l, r, v);
        if (l == r) add_tag[u] = 0;
    }
    void collect(int u, int l, int r, vector<T>& a) {
        if (l == r) {
            a[l] = tr[u].sum;
            return;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        collect(u << 1, l, mid, a);
        collect(u << 1 | 1, mid + 1, r, a);
    }
    template<class F>
    int find_first_dfs(int u, int l, int r, int ql, int qr, F& check) {
        if (qr < l || r < ql) return n;
        if (ql <= l && r <= qr && !check(tr[u])) return n;
        if (l == r) return l;
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        int res = find_first_dfs(u << 1, l, mid, ql, qr, check);
        if (res != n) return res;
        return find_first_dfs(u << 1 | 1, mid + 1, r, ql, qr, check);
    }
    template<class F>
    int find_last_dfs(int u, int l, int r, int ql, int qr, F& check) {
        if (qr < l || r < ql) return -1;
        if (ql <= l && r <= qr && !check(tr[u])) return -1;
        if (l == r) return l;
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        int res = find_last_dfs(u << 1 | 1, mid + 1, r, ql, qr, check);
        if (res != -1) return res;
        return find_last_dfs(u << 1, l, mid, ql, qr, check);
    }
    template<class F>
    int bisect_right_dfs(int u, int l, int r, int ql, int qr, Node& cur, bool& empty, F& check) {
        if (qr < l || r < ql) return n;
        if (ql <= l && r <= qr) {
            Node nxt = empty ? tr[u] : merge(cur, tr[u]);
            if (check(nxt)) {
                cur = nxt;
                empty = false;
                return n;
            }
            if (l == r) return l;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        int res = bisect_right_dfs(u << 1, l, mid, ql, qr, cur, empty, check);
        if (res != n) return res;
        return bisect_right_dfs(u << 1 | 1, mid + 1, r, ql, qr, cur, empty, check);
    }
    template<class F>
    int bisect_left_dfs(int u, int l, int r, int ql, int qr, Node& cur, bool& empty, F& check) {
        if (qr < l || r < ql) return -1;
        if (ql <= l && r <= qr) {
            Node nxt = empty ? tr[u] : merge(tr[u], cur);
            if (check(nxt)) {
                cur = nxt;
                empty = false;
                return -1;
            }
            if (l == r) return l;
        }
        pushdown(u, l, r);
        int mid = (l + r) >> 1;
        int res = bisect_left_dfs(u << 1 | 1, mid + 1, r, ql, qr, cur, empty, check);
        if (res != -1) return res;
        return bisect_left_dfs(u << 1, l, mid, ql, qr, cur, empty, check);
    }
};


/**
 * 懒标记线段树怎么写（多个标记时）
 * 懒标记线段树的关键在于维护把标记贡献到当且节点 (apply) 并将标记下传给儿子 (pushdown)
 * 在 apply 与 pushdown 时，处理不同标记的先后顺序是很重要的
 * 
 * 节点 u 上的懒标记 tag 代表：u 以及是正确的真实值了，u 子树内不包括 u 的所有节点带有标记 tag
 * apply 代表将当前线段树节点 u 的 tag 给贡献到自身数据上
 * pushdown 代表把标记下传两个儿子，并清空自己的标记
 * 
 * 一. 
 * 对于 apply 一个新的值，分两步走：
 * 1. 把节点标记转化成自身真实值贡献；
 * 2. 把新的 tag 值和已有 tag 值相融合；这里考虑不同 tag 的复合要注意如何维持一个正确的仿射变换（但 set 的优先级太大了，有 set_tag 的化要分别讨论有 set_tag 和没有 set_tag 的仿射变换）；
 *    注意这个仿射变换 apply 维护的先后关系就是 pushdown 中下传标记的顺序
 *    这个顺序不变量意味着，apply 前后的仿射公式是一样的（例如 set -> set，没有 set 时 m*x + c -> set 或 m * x + c）
 *      以区间和查询和区间加，区间乘为例，显然需要维护一个 add_tag 和 mul_tag；
 *      对于 apply_add(u,l,r,v)，那么区间会加上 (r-l+1)*v，有 (x*m+a)+c = x*m + a+c，因此 mul_tag 不会被影响，而 add_tag 会加上 v
 *      对于 apply_mul(u,l,r,v)，那么区间会加上 tr[u].sum*(v-1)，如果有加法标记，那 (x*m+c)*v = x*m*v + c*v，因此 mul_tag*v, add_tag*v
 * 
 * 二. 
 * 对于 pushdown 一个节点：
 * 按照 tags 的优先级顺序考虑，对于左右儿子都 apply 这个 tag，并把当且节点的 tag 变成单位元
 *      还是以同样的例子，显然乘法优先级更高；
 *      因此先对于左右儿子 apply_mul，再把当前节点的 mul_tag 设为 1，再对于左右儿子 apply_add，再把当前节点的 add_tag 设为 0
 * 
 * 三.
 * 对于修改一个节点：
 * Base case 是递归到节点完全包含于修改区间 (ql <= l && r <= qr)，这时候直接相应的对这个节点 apply tag
 * 否则先要 pushdown 这个节点，再判断左右儿子区间是否和查询区间有相交 (ql<= mid 左，qr > mid 右)，然后递归修改，最后 pushup 上来
 * 
 * 四.
 * 对于查询一个节点：
 * Base case 也是递归到节点完全包含于修改区间，这时候返回当前 node 的统计值
 * 否则先要 pushdown 这个节点，再分别统计左右儿子的信息并做融合。不用 pushup。
 */
int p;
// 前置条件：构造数组非空，p>0 且使用期间不变；区间合法且非空。查询返回 [0,p-1] 的余数。
namespace lazy_variants_detail {
    inline size_t capacity(int n) {
        size_t cap = 1;
        while (cap < size_t(n)) cap <<= 1;
        return cap;
    }
}

struct LazySegTree2 {
    int n;
    vector<int> tr, add_tag, mul_tag;

    LazySegTree2(const vll& a) : n(a.size()) {
        size_t cap = lazy_variants_detail::capacity(n);
        tr.resize(cap * 2);
        add_tag.resize(cap);
        mul_tag.assign(cap, 1);
        build(1, 0, n - 1, a);
    }
    void pushup(int u) { pull(u); }
    void apply_add(int u, int l, int r, ll v) { apply(u, r - l + 1, 1, residue(v)); }
    void apply_mul(int u, int l, int r, ll v) { apply(u, r - l + 1, residue(v), 0); }
    void pushdown(int u, int l, int r) {
        if (l < r) push(u, l, r);
    }
    void build(int u, int l, int r, const vll& a) { build_tree(u, l, r, a); }
    void add(int u, int l, int r, int ql, int qr, ll v) {
        if (int b = residue(v)) update(u, l, r, ql, qr, 1, b);
    }
    void add(int l, int r, ll v) { add(1, 0, n - 1, l, r, v); }
    void mul(int u, int l, int r, int ql, int qr, ll v) {
        int m = residue(v);
        if (m != 1) update(u, l, r, ql, qr, m, 0);
    }
    void mul(int l, int r, ll v) { mul(1, 0, n - 1, l, r, v); }
    ll query(int u, int l, int r, int ql, int qr) { return fold(u, l, r, ql, qr); }
    ll query(int l, int r) { return query(1, 0, n - 1, l, r); }

protected:
    static int residue(ll v) {
        if (static_cast<unsigned long long>(v) < unsigned(p)) return int(v);
        v %= p;
        return int(v < 0 ? v + p : v);
    }
    void apply(size_t u, int len, int m, int b) {
        // m、b 与 tr[u] 都已取模。两项乘积之和也在 ll 范围内。
        tr[u] = (ll(m) * tr[u] + ll(b) * len) % p;
        if (len == 1) return;
        if (m == 1) {
            add_tag[u] = add_mod(add_tag[u], b);
        } else if (m == 0) {
            mul_tag[u] = 0;
            add_tag[u] = b;
        } else {
            mul_tag[u] = mul_tag[u] == 1 ? m : int(ll(m) * mul_tag[u] % p);
            add_tag[u] = add_tag[u] ? int((ll(m) * add_tag[u] + b) % p) : b;
        }
    }
    void update(size_t u, int l, int r, int ql, int qr, int m, int b) {
        if (ql <= l && r <= qr) {
            apply(u, r - l + 1, m, b);
            return;
        }
        push(u, l, r);
        int mid = l + (r - l) / 2;
        if (ql <= mid) update(u << 1, l, mid, ql, qr, m, b);
        if (qr > mid) update(u << 1 | 1, mid + 1, r, ql, qr, m, b);
        pull(u);
    }

private:
    static int add_mod(int a, int b) {
        unsigned sum = unsigned(a) + unsigned(b);
        return int(sum >= unsigned(p) ? sum - unsigned(p) : sum);
    }
    void pull(size_t u) { tr[u] = add_mod(tr[u << 1], tr[u << 1 | 1]); }
    void push(size_t u, int l, int r) {
        int m = mul_tag[u], b = add_tag[u];
        if (m == 1 && !b) return;
        int mid = l + (r - l) / 2;
        apply(u << 1, mid - l + 1, m, b);
        apply(u << 1 | 1, r - mid, m, b);
        mul_tag[u] = 1;
        add_tag[u] = 0;
    }
    void build_tree(size_t u, int l, int r, const vll& a) {
        if (l == r) {
            tr[u] = residue(a[l]);
            return;
        }
        int mid = l + (r - l) / 2;
        build_tree(u << 1, l, mid, a);
        build_tree(u << 1 | 1, mid + 1, r, a);
        mul_tag[u] = 1;
        add_tag[u] = 0;
        pull(u);
    }
    int fold(size_t u, int l, int r, int ql, int qr) {
        if (ql <= l && r <= qr) return tr[u];
        push(u, l, r);
        int mid = l + (r - l) / 2;
        if (qr <= mid) return fold(u << 1, l, mid, ql, qr);
        if (ql > mid) return fold(u << 1 | 1, mid + 1, r, ql, qr);
        return add_mod(fold(u << 1, l, mid, ql, qr), fold(u << 1 | 1, mid + 1, r, ql, qr));
    }
};


/**
 * 练习 1：区间 set、mul、add 与区间和。
 *
 * 懒标记为 m*x+b，set(v) 对应 m=0、b=v。
 * 先应用已有标记，再应用本次变换。mul(v) 同时乘 m 和 b，add(v) 只增加 b。
 * 前置条件与 LazySegTree2 相同。
 */
struct LazySegTree3 : LazySegTree2 {
    LazySegTree3(vll& a) : LazySegTree2(a) {}
    void build(int u, int l, int r, vll& a) { LazySegTree2::build(u, l, r, a); }
    void apply_set(int u, int l, int r, ll v) { apply(u, r - l + 1, 0, residue(v)); }
    void set(int u, int l, int r, int ql, int qr, ll v) {
        update(u, l, r, ql, qr, 0, residue(v));
    }
    void set(int l, int r, ll v) { set(1, 0, n - 1, l, r, v); }
};


/**
 * 练习 2：操作为区间+k，查询为区间均值/方差，如何维护？
 *
 * 维护区间和与离均差平方和 M2 = sum (X - avg)^2。区间加只更新区间和。
 * 合并两段时，两段各自的 M2 之和还要加上均值差的平方乘 lenL * lenR / (lenL + lenR)。
 * var 返回 M2 / len，query 用 M2 + sum * avg 还原平方和。
 *
 * 类似维护次方和的，可见 https://atcoder.jp/contests/aalc001/tasks/aalc001_g
 * 例如三次方和，sum (a[i]+k)^3 = sum a[i]^3 + 3k sum a[i]^2 + 3k^2 sum a[i] + k^3*len。
 * 用旧的各阶矩计算增量时，从最高阶开始更新，避免使用已加过 k 的低阶矩。
 * 前置条件：构造数组非空；修改、查询区间合法且非空。
 */
struct LazySegTree4 {
    static constexpr long double INF = numeric_limits<long double>::max() / 2;
    struct Node {
        long double sum, sum2;  // sum x, sum x^2
    };
    struct Moment {
        long double sum, m2;
    };

    int n;
    Node E = {0, 0};
    vector<Moment> tr;
    vector<long double> add_tag;

    LazySegTree4(const vector<long double>& a) : n(a.size()) {
        size_t cap = lazy_variants_detail::capacity(n);
        tr.resize(cap * 2);
        add_tag.resize(cap);
        length.resize(cap);
        build(1, 0, n - 1, a);
    }
    Node merge(const Node& a, const Node& b) { return {a.sum + b.sum, a.sum2 + b.sum2}; }
    void pushup(int u) { pull(u, length[u]); }
    void apply_add(int u, int l, int r, long double v) { apply(u, r - l + 1, v); }
    void pushdown(int u, int l, int r) {
        if (l < r) push(u, l, r);
    }
    void build(int u, int l, int r, const vector<long double>& a) { build_tree(u, l, r, a); }
    void add(int u, int l, int r, int ql, int qr, long double v) {
        if (v) update(u, l, r, ql, qr, v);
    }
    void add(int l, int r, long double v) {
        l = max(l, 0), r = min(r, n - 1);
        if (l <= r) add(1, 0, n - 1, l, r, v);
    }
    Node query(int u, int l, int r, int ql, int qr) {
        Moment a = fold<true>(u, l, r, ql, qr);
        int len = min(r, qr) - max(l, ql) + 1;
        return {a.sum, a.m2 + a.sum * (a.sum / len)};
    }
    Node query(int l, int r) {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r ? query(1, 0, n - 1, l, r) : E;
    }
    long double avg(int l, int r) {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r ? fold<false>(1, 0, n - 1, l, r).sum / (r - l + 1) : 0;
    }
    long double var(int l, int r) {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r ? fold<true>(1, 0, n - 1, l, r).m2 / (r - l + 1) : 0;
    }

private:
    vector<int> length;

    static Moment combine(const Moment& a, const Moment& b, int len_a, int len_b) {
        if (len_a == len_b) {
            long double delta = a.sum - b.sum;
            return {a.sum + b.sum, a.m2 + b.m2 + (delta * 0.5L) * (delta / len_a)};
        }
        long double delta = a.sum / len_a - b.sum / len_b;
        long double weight = static_cast<long double>(len_a) * len_b / (len_a + len_b);
        return {a.sum + b.sum, a.m2 + b.m2 + delta * (delta * weight)};
    }
    void pull(size_t u, int len) {
        int right = len / 2;
        tr[u] = combine(tr[u << 1], tr[u << 1 | 1], len - right, right);
    }
    void apply(size_t u, int len, long double v) {
        tr[u].sum += v * len;
        if (len > 1) add_tag[u] += v;
    }
    void push(size_t u, int l, int r) {
        if (long double v = add_tag[u]) {
            int mid = l + (r - l) / 2;
            apply(u << 1, mid - l + 1, v);
            apply(u << 1 | 1, r - mid, v);
            add_tag[u] = 0;
        }
    }
    void build_tree(size_t u, int l, int r, const vector<long double>& a) {
        if (l == r) {
            tr[u] = {a[l], 0};
            return;
        }
        int mid = l + (r - l) / 2;
        build_tree(u << 1, l, mid, a);
        build_tree(u << 1 | 1, mid + 1, r, a);
        add_tag[u] = 0;
        length[u] = r - l + 1;
        pull(u, length[u]);
    }
    void update(size_t u, int l, int r, int ql, int qr, long double v) {
        if (ql <= l && r <= qr) {
            apply(u, r - l + 1, v);
            return;
        }
        push(u, l, r);
        int mid = l + (r - l) / 2;
        if (ql <= mid) update(u << 1, l, mid, ql, qr, v);
        if (qr > mid) update(u << 1 | 1, mid + 1, r, ql, qr, v);
        pull(u, r - l + 1);
    }
    template<bool NeedM2>
    Moment fold(size_t u, int l, int r, int ql, int qr) {
        if (ql <= l && r <= qr) return tr[u];
        push(u, l, r);
        int mid = l + (r - l) / 2;
        if (qr <= mid) return fold<NeedM2>(u << 1, l, mid, ql, qr);
        if (ql > mid) return fold<NeedM2>(u << 1 | 1, mid + 1, r, ql, qr);
        Moment a = fold<NeedM2>(u << 1, l, mid, ql, qr);
        Moment b = fold<NeedM2>(u << 1 | 1, mid + 1, r, ql, qr);
        if constexpr (NeedM2) return combine(a, b, mid - max(l, ql) + 1, min(r, qr) - mid);
        else return {a.sum + b.sum, 0};
    }
};


/**
 * 线段树上二分专题讲解：
 * 有两种类型的二分（单点与区间），要分辨什么时候用哪个：
 *      find_first: 答案由某个单点 a[i] 是否满足条件决定。check(node) 表示这个节点区间里是否可能存在这样的点
 *      bisect_right: 答案由整个累计区间 [l,i] 是否满足条件决定。check(node) 表示当前累计区间还未越过边界，可以争端合并
 * 大部分线段树上二分的难题采用的是 max_right；find_first 只适合处理找一个单点，而 bisect_right 适合处理性质or限制是跨区间的题目
 * 
 * 例子：
 * find_first 形：
 * 1. 找第一个 >=v 的 a[i]：int p = tr.find_first(l, r, [&](auto node) { return node.mx >= v; }); 否则最大值都没有 v，这个区间中肯定没有符合的点
 * 2. 找第一个 a[i] 不在 [lo,hi] 的范围：int p = tr.find_first(l, r, [&](auto node) { return a[i].mn < lo || a[i].mx > high; }); 
 * 
 * bisect_right 形（注意check条件要写**反向**，因为找的是第一个不满足点）：
 * 1. 第一个 p，使得 sum(l,p)>=k: int p = tr.bisect_right(l, r, [&](auto node) { return node.sum < k; }); 注意这里返回第一个不满足 check 的，所以 check 要和希望的方向取反
 * 2. 最后一个 p，使得 l 到 p 的所有元素都在 [lo,hi] 区间：int p = tr.bisect_right(l, r, [&](auto node) { return lo <= node.mn && node.mx <= hi; }) - 1;
 * 接下来假设节点维护了 pre:最长全1前缀，suf:最长全1后缀，mx:最长连续1
 * 3. 第一个 p，使得 [l,p] 中出现连续 k 个 1：int p = tr.bisect_right(l, r, [&](auto node) { return node.mx < k; });  如果连续1个数比k小就一直往右合并，直到第一个不满足的位置即为第一个满足==k个连续1的位置。
 */


/**
 * 附：01 线段树：值只有 0，1 的线段树
 * 【P2572】
 * Node 维护前缀 1 个数，后缀 1 个数，最大连续 1 个数，区间长度，前缀 0 个数，后缀 0 个数，最大连续 0 个数，1 的总个数
 * 支持区间 set，区间 neg（0变1，1变0）
 * 查询1返回1的总数，查询2返回最大连续1个数
 * 前置条件：构造数组非空且元素仅为 0/1；set 的赋值也仅为 0/1；区间合法且非空
 */
template<class T>
struct LazySegTree01 {
    static constexpr T INF = numeric_limits<T>::max() / 2;
    struct Node {
        T pre, suf, mx, len;
        T pre0, suf0, mx0;
        T sum;
    };

    int n;
    Node E = {};
    vector<Node> tr;
    // 最低位取反把 Keep 与 Flip、SetZero 与 SetOne 分别交换。
    enum Tag : unsigned char { Keep, Flip, SetZero, SetOne };
    vector<Tag> tag;

    LazySegTree01(const vector<T>& a) : n(a.size()) {
        size_t cap = lazy_variants_detail::capacity(n);
        tr.assign(cap * 2, E);
        tag.assign(cap, Keep);
        build(1, 0, n - 1, a);
    }
    Node merge(const Node& a, const Node& b) {
        Node res;
        res.pre = a.len == a.pre ? a.len + b.pre : a.pre;
        res.suf = b.len == b.suf ? b.len + a.suf : b.suf;
        res.mx = max(max(a.mx, b.mx), T(a.suf + b.pre));
        res.len = a.len + b.len;
        res.pre0 = a.len == a.pre0 ? a.len + b.pre0 : a.pre0;
        res.suf0 = b.len == b.suf0 ? b.len + a.suf0 : b.suf0;
        res.mx0 = max(max(a.mx0, b.mx0), T(a.suf0 + b.pre0));
        res.sum = a.sum + b.sum;
        return res;
    }
    void pushup(int u) { pull(u); }
    void apply_set(int u, int l, int r, T v) { assign(u, r - l + 1, v); }
    void apply_neg(int u) { flip(u); }
    void pushdown(int u, int l, int r) {
        if (l < r) push(u, l, r);
    }
    void build(int u, int l, int r, const vector<T>& a) { build_tree(u, l, r, a); }
    void set(int u, int l, int r, int ql, int qr, T v) { update<true>(u, l, r, ql, qr, v); }
    void set(int l, int r, T v) {
        l = max(l, 0), r = min(r, n - 1);
        if (l <= r) set(1, 0, n - 1, l, r, v);
    }
    void neg(int u, int l, int r, int ql, int qr) { update<false>(u, l, r, ql, qr, 0); }
    void neg(int l, int r) {
        l = max(l, 0), r = min(r, n - 1);
        if (l <= r) neg(1, 0, n - 1, l, r);
    }
    Node query(int u, int l, int r, int ql, int qr) { return fold(u, l, r, ql, qr); }
    Node query(int l, int r) {
        l = max(l, 0), r = min(r, n - 1);
        return l <= r ? query(1, 0, n - 1, l, r) : E;
    }
    T query1(int l, int r) { return query(l, r).sum; }
    T query2(int l, int r) { return query(l, r).mx; }

private:
    void pull(size_t u) { tr[u] = merge(tr[u << 1], tr[u << 1 | 1]); }
    void assign(size_t u, int len, T v) {
        T ones = v ? T(len) : 0, zeros = v ? 0 : T(len);
        tr[u] = {ones, ones, ones, T(len), zeros, zeros, zeros, ones};
        if (len > 1) tag[u] = v ? SetOne : SetZero;
    }
    void flip(size_t u) {
        Node& a = tr[u];
        swap(a.pre, a.pre0);
        swap(a.suf, a.suf0);
        swap(a.mx, a.mx0);
        a.sum = a.len - a.sum;
        if (a.len > 1) tag[u] = Tag(tag[u] ^ 1);
    }
    void push(size_t u, int l, int r) {
        Tag t = tag[u];
        if (t == Keep) return;
        if (t == Flip) {
            flip(u << 1);
            flip(u << 1 | 1);
        } else {
            int mid = l + (r - l) / 2;
            T v = t == SetOne;
            assign(u << 1, mid - l + 1, v);
            assign(u << 1 | 1, r - mid, v);
        }
        tag[u] = Keep;
    }
    void build_tree(size_t u, int l, int r, const vector<T>& a) {
        if (l == r) {
            assign(u, 1, a[l]);
            return;
        }
        int mid = l + (r - l) / 2;
        build_tree(u << 1, l, mid, a);
        build_tree(u << 1 | 1, mid + 1, r, a);
        tag[u] = Keep;
        pull(u);
    }
    template<bool Set>
    void update(size_t u, int l, int r, int ql, int qr, T v) {
        if (ql <= l && r <= qr) {
            if constexpr (Set) assign(u, r - l + 1, v);
            else flip(u);
            return;
        }
        push(u, l, r);
        int mid = l + (r - l) / 2;
        if (ql <= mid) update<Set>(u << 1, l, mid, ql, qr, v);
        if (qr > mid) update<Set>(u << 1 | 1, mid + 1, r, ql, qr, v);
        pull(u);
    }
    Node fold(size_t u, int l, int r, int ql, int qr) {
        if (ql <= l && r <= qr) return tr[u];
        push(u, l, r);
        int mid = l + (r - l) / 2;
        if (qr <= mid) return fold(u << 1, l, mid, ql, qr);
        if (ql > mid) return fold(u << 1 | 1, mid + 1, r, ql, qr);
        return merge(fold(u << 1, l, mid, ql, qr), fold(u << 1 | 1, mid + 1, r, ql, qr));
    }
};

