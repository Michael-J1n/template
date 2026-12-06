#include <bits/stdc++.h>
using namespace std;

/**
 * 01 Trie / Xor Trie
 * 
 * 状态定义：
 * 维护一个可重复集合，节点 u 表示某个二进制前缀，t[u].ch[0/1] 表示下一位为 0/1 的儿子，t[u].cnt 表示这个前缀下当前存在的数的个数。
 * B 表示最高位，默认 int 为 30，long long 为 62，因此默认维护非负整数值域 [0, 2^(B+1)-1]。
 * 前置条件：T 按非负整数/无符号位模式解释，0<=B<类型位数；需选择、取最值的操作在非空集合上调用且 k 合法。
 * 
 * 操作：
 * XorTrie(B)：指定最高位为 B 的初始化，不传参即用默认值
 * XorTrie(vec, B)：用 vector 初始化
 * insert(x)：插入一个 x。
 * count(x)：查询 x 的出现次数。
 * remove(x)：删除一个 x，不存在则不操作。
 * erase(x)：删除 x 的所有出现。
 * kth(k)：查询集合中第 k 小的数，k 为 1-based，不存在返回 numeric_limits<T>::min()。
 * rank(x)：查询集合中严格小于 x 的数的个数。
 * query_max(x)：查询 max{x^y}，y 在集合中，空集返回 numeric_limits<T>::min()。
 * query_max_val(x)：查询一个 y，使得 x^y 最大，空集返回 -1。
 * query_min(x)：查询 min{x^y}，y 在集合中，空集返回 numeric_limits<T>::max()。
 * query_min_val(x)：查询一个 y，使得 x^y 最小，空集返回 -1。
 * size()：查询集合大小（即元素总数）。
 * empty()：判断集合是否为空。
 * clear()：清空集合。
 * prev(x)：查询最大的 < x 的数，不存在返回 numeric_limits<T>::min()。
 * prev_eq(x)：查询最大的 <= x 的数，不存在返回 numeric_limits<T>::min()。
 * lower_bound(x)：查询最小的 >= x 的数，不存在返回 numeric_limits<T>::min()。
 * upper_bound(x)：查询最小的 > x 的数，不存在返回 numeric_limits<T>::min()。
 * count_xor_less(x, k)：查询满足 (x^y)<k 的 y 的个数。
 * count_xor_leq(x, k)：查询满足 (x^y)<=k 的 y 的个数。
 * kth_xor(x, k)：查询第 k 小的 x^y，k 为 1-based，不存在返回 numeric_limits<T>::min()。
 * kth_xor_val(x, k)：查询一个 y，使得 x^y 是第 k 小，空集或 k 非法返回 -1。
 * dfs(): 在 01 Trie 上进行 DFS 统计的模板
 * 
 * 复杂度：
 * 所有操作 O(B)，空间 O(插入次数 * B)，删除不回收节点，只减少 cnt。
 * 
 * 注意：
 * T 应该为 signed 整数类型，常用 int / long long。
 * 模板只适合维护非负数；如果插入负数，rank / kth / prev / lower_bound 的普通整数有序语义不成立。
 * 自定义 B 时需要保证 0 <= B < numeric_limits<T>::digits，否则移位和返回值语义可能出错。
 * 构造函数第二个参数和 reserve_nodes(cap) 可预留节点容量；clear() 清空但保留容量。
 */
template<class T = int>
struct XorTrie {
    static_assert(is_signed_v<T>);
    using U = make_unsigned_t<T>;
    struct Node {
        int ch[2], cnt;
        Node() { ch[0] = ch[1] = -1, cnt = 0; }
    };
    vector<Node> t;
    int B;
    XorTrie(int _B = numeric_limits<T>::digits - 1, int cap = 0) : B(_B) {
        if (cap) t.reserve(cap + 1);
        t.emplace_back();
    }
    explicit XorTrie(const vector<T>& a, int _B = numeric_limits<T>::digits - 1, int cap = 0)
        : XorTrie(_B, cap) {
        for (T x : a) insert(x);
    }
    void reserve_nodes(int cap) { t.reserve(cap + 1); }
    void insert(T x) {
        int u = 0;
        ++t[u].cnt;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1);
            if (t[u].ch[c] == -1) t[u].ch[c] = t.size(), t.emplace_back();
            u = t[u].ch[c], ++t[u].cnt;
        }
    }
    int count(T x) {
        int u = 0;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1);
            u = t[u].ch[c];
            if (u == -1) return 0;
        }
        return t[u].cnt;
    }
    void remove(T x) {
        if (!count(x)) return;
        int u = 0;
        --t[u].cnt;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1);
            u = t[u].ch[c], --t[u].cnt;
        }
    }
    void erase(T x) {
        int k = count(x), u = 0;
        if (!k) return;
        t[u].cnt -= k;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1);
            u = t[u].ch[c], t[u].cnt -= k;
        }
    }
    T kth(int k) {
        if (k <= 0 || k > t[0].cnt) return numeric_limits<T>::min();
        int u = 0;
        T res = 0;
        for (int b = B; ~b; --b) {
            int l = t[u].ch[0], lc = (l == -1 ? 0 : t[l].cnt);
            if (k <= lc) u = l;
            else k -= lc, u = t[u].ch[1], res |= T(U(1) << b);
        }
        return res;
    }
    int rank(T x) {
        int u = 0, res = 0;
        for (int b = B; ~b; --b) {
            if (u == -1) break;
            int c = int((U(x) >> b) & 1);
            if (c) {
                int l = t[u].ch[0];
                if (l != -1) res += t[l].cnt;
            }
            u = t[u].ch[c];
        }
        return res;
    }
    T query_max(T x) {
        if (!t[0].cnt) return numeric_limits<T>::min();
        int u = 0;
        T res = 0;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1), v = t[u].ch[c ^ 1];
            if (v != -1 && t[v].cnt > 0) res |= T(U(1) << b), u = v;
            else u = t[u].ch[c];
        }
        return res;
    }
    T query_max_val(T x) {
        if (!t[0].cnt) return T(-1);
        int u = 0;
        T y = 0;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1), w = c ^ 1, v = t[u].ch[w], bit;
            if (v != -1 && t[v].cnt > 0) bit = w, u = v;
            else bit = c, u = t[u].ch[c];
            y |= T(U(bit) << b);
        }
        return y;
    }
    T query_min(T x) {
        if (!t[0].cnt) return numeric_limits<T>::max();
        int u = 0;
        T res = 0;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1), v = t[u].ch[c];
            if (v != -1 && t[v].cnt > 0) u = v;
            else u = t[u].ch[c ^ 1], res |= T(U(1) << b);
        }
        return res;
    }
    T query_min_val(T x) {
        if (!t[0].cnt) return T(-1);
        int u = 0;
        T y = 0;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1), v = t[u].ch[c], bit;
            if (v != -1 && t[v].cnt > 0) bit = c, u = v;
            else bit = c ^ 1, u = t[u].ch[c ^ 1];
            y |= T(U(bit) << b);
        }
        return y;
    }
    int size() { return t[0].cnt; }
    bool empty() { return !t[0].cnt; }
    void clear() { t.clear(); t.emplace_back(); }
    T prev(T x) { return kth(rank(x)); }
    T prev_eq(T x) { return kth(rank(x) + count(x)); }
    T lower_bound(T x) { return kth(rank(x) + 1); }
    T upper_bound(T x) { return kth(rank(x) + count(x) + 1); }
    int count_xor_less(T x, T k) {
        if (k <= 0) return 0;
        if (B + 1 < numeric_limits<T>::digits && k >= T(U(1) << (B + 1))) return t[0].cnt;
        int u = 0, res = 0;
        for (int b = B; ~b && u != -1; --b) {
            int c = int((U(x) >> b) & 1), v = int((U(k) >> b) & 1);
            if (v) {
                int same = t[u].ch[c];
                if (same != -1) res += t[same].cnt;
                u = t[u].ch[c ^ 1];
            } else {
                u = t[u].ch[c];
            }
        }
        return res;
    }
    int count_xor_leq(T x, T k) {
        if (k < 0) return 0;
        T lim = (B + 1 == numeric_limits<T>::digits ? numeric_limits<T>::max() : T((U(1) << (B + 1)) - 1));
        if (k >= lim) return t[0].cnt;
        return count_xor_less(x, k + 1);
    }
    T kth_xor(T x, int k) {
        if (k <= 0 || k > t[0].cnt) return numeric_limits<T>::min();
        int u = 0;
        T res = 0;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1), same = t[u].ch[c], sc = (same == -1 ? 0 : t[same].cnt);
            if (k <= sc) u = same;
            else k -= sc, u = t[u].ch[c ^ 1], res |= T(U(1) << b);
        }
        return res;
    }
    T kth_xor_val(T x, int k) {
        if (k <= 0 || k > t[0].cnt) return T(-1);
        int u = 0;
        T y = 0;
        for (int b = B; ~b; --b) {
            int c = int((U(x) >> b) & 1), same = t[u].ch[c], sc = (same == -1 ? 0 : t[same].cnt);
            if (k <= sc) y |= T(U(c) << b), u = same;
            else k -= sc, y |= T(U(c ^ 1) << b), u = t[u].ch[c ^ 1];
        }
        return y;
    }

    /**
     * 功能：01 Trie 通用 DFS 框架，根据题目修改递归转移
     * 参数：
     *   u：当前节点编号，根节点为 0
     *   b：当前待处理的二进制位，初始为 B（最大位数），叶节点为 -1
     *   p：已经确定的数值前缀，未确定的低 b+1 位均为 0
     * 返回：根据题目定义
     * 复杂度：O(Trie 节点数)，递归栈空间 O(log V)
     * 
     * 一般来说，可以分为当前节点的贡献（例如 T(U(1))<<b），以及左右两边的贡献。递归选择不同子树不代表删除了这颗子树之外的元素，我们可以在递归返回后当前节点合并信息.
     */
    // dfs(u, b, p) 表示在高位前缀为 p 的情况下，处理子树 u 中所有元素的第 b 位及以下，返回对应的子问题答案。
    T dfs(int u, int b, T p) {
        if (u == -1 || !t[u].cnt) return 0;  // 节点不存在，或者子树内所有元素均已被删除

        int dep = B - b;  // 当前节点的深度 = 从根节点到当前节点经过的边数 = 已经确定的二进制位数
        int rem = b + 1;  // 剩余未确定的位数，包含当前节点这一位
        int cnt = t[u].cnt; // 当前子树的元素总数，包含重复元素
        int l = t[u].ch[0], r = t[u].ch[1]; // 左右儿子编号；两个儿子代表当前位取 0 还是 1
        int lc = l == -1 ? 0 : t[l].cnt, rc = r == -1 ? 0 : t[r].cnt; // 左右子树元素数量
        T lo = p, hi = p | T((U(1) << (b + 1)) - 1);  // 当前节点对应的理论值域闭区间 [lo, hi]；注意：不是子树中实际存在的最小值和最大值

        if (b < 0) {
            // 到达叶节点；p：完整数值，cnt：该数值的出现次数，lo == hi == p
            return 0;
        }

        T x = 0, y = 0; // 左右子树的递归返回值
        if (lc) x = dfs(l, b - 1, p);  // 左子树递归，当前位取 0，数值前缀保持不变
        if (rc) y = dfs(r, b - 1, p | T(U(1) << b));  // 右子树递归，当前位取 1，设置数值前缀的第 b 位

        // 根据题目，利用当前节点信息及左右子树返回值进行转移
        T res = 0;
        return res;
    }
    T dfs() { return dfs(0, B, 0); }
};
