#include <bits/stdc++.h>
using namespace std;
const int mod = 1e9 + 7;

/**
 * 可以使用矩阵加速的状态转移，快速求作用 k 次后的结果
 * 例如 dp[t+1][j] = sum_i(dp[t][i] * w[i][j])；具体需要自己写出矩阵递推式
 * 
 * 规定：dp 数组用列向量表示，为 dp_i = [dp[0],dp[1],..,dp[n-1]]^T 的形式；dp_i[j] 表示第 i 次转移后 dp 数组中第 j 个的值。
 * 转移矩阵记为 M，有：ndp = M * dp，因此 dp_k = M^k * dp_0；其中 dp_0 为 dp 的初值数组，dp_k 为转移 k 次后的矩阵。
 * 矩阵的不变量：M[v][u] = 旧状态 u 对新状态 v 的贡献系数。
 * 
 * 重点：矩阵如何写出
 * 1. 填表法，例如有 f[i] = sum_{some j} a[j]*f[j]，那么有：M[i][j] += a[j]（j 以系数 a[j] 贡献给 i）.
 * 2. 刷表法，例如有 nf[v] += a[u]*f[u]，那么有：M[v][u] += a[u]（u 以系数 a[u] 贡献给 v）.
 *           或者类似 f[u][t] = sum_v a[v]*f[v]，等价于 nf[u] = sum_v a[v]*f[v]，有 M[u][v]+=a[v]
 * 总结：填表法是显式写出线性组合后提取系数；刷表法是在枚举转移的过程中逐步累加系数。本质完全一样。
 * 可以先用一轮朴素 dp 转移模拟把矩阵的系数全部求出，再进行快速幂。
 * 
 * 复杂度：O(n^3 logk)
 */
using Matrix = vector<vector<long long>>;
Matrix mul(const Matrix& a, const Matrix& b) {
    int n = a.size(), m = b.size(), k = b[0].size();
    Matrix c(n, vector<long long>(k));
    for (int i = 0; i < n; ++i) {
        for (int t = 0; t < m; ++t) {
            if (!a[i][t]) continue;
            for (int j = 0; j < k; ++j) (c[i][j] += a[i][t] * b[t][j] % mod) %= mod;
        }
    }
    return c;
}
Matrix qpow(Matrix a, long long b) {
    int n = a.size();
    Matrix res(n, vector<long long>(n));
    for (int i = 0; i < n; ++i) res[i][i] = 1;
    while (b) {
        if (b & 1) res = mul(res, a);
        b >>= 1;
        if (b) a = mul(a, a);
    }
    return res;
}
/**
 * 示例用法：
 * Matrix M(n,vll(n)), f(n,vll(1));  // dp 数组有 n 个状态
 * f = mul(qpow(M,k),f);             // f = M^k * f_0
 */