#include <bits/stdc++.h>
using namespace std;

/**
 * 记忆化搜索模板
 * 注意：
 * 1. Base case 要正确处理；特殊 base case 要提前返回不要等读取 memo
 * 2. 记得将结果存储在 memo 中
 * 3. 如果 dfs 值可能为 1 时，把 -1 的哨兵值换成 INT_MIN / LLONG_MIN！
 *    特别的，返回的不可达状态也不能和哨兵值相同！可以例如，不可达的返回 -0x3f3f3f3f，没有被更新的储存 INT_MIN 这样。哨兵值在被 auto&res=memo 取出后，一定要把 res 先更新成不可达状态，不要保留哨兵值
 */
void solve() {
    string s; cin >> s;
    int n = s.size();
    vector memo(n, vector<int>(n, -1));
    auto dfs = [&](this auto&& dfs, int l, int r) -> int {
    	if (l == r || l > r) return 0;
    	if (memo[l][r] != -1) return memo[l][r];
    	auto& res = memo[l][r];
    	if (s[l] == s[r]) res = dfs(l + 1, r - 1);
    	else res = 1 + min(dfs(l + 1, r), dfs(l, r - 1));
    	return res;
    };
    cout << dfs(0, n - 1) << endl;
}