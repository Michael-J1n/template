#include "../_common/range_add_block.cpp"
#include "../_common/tree_order.hpp"

// 路径加 + 路径 cnt[<=x] 个数
// NQ(a, edges).add(u, v, val)，count_le(u, v, x)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeOrder<RangeAddBlock>;
