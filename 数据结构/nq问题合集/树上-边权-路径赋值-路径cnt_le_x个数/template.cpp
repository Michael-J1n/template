#include "../_common/range_assign_block.cpp"
#include "../_common/tree_order.hpp"

// 路径赋值 + 路径 cnt[<=x] 个数
// NQ(n, edges, root).set(u, v, val)，count_le(u, v, x)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeOrder<RangeAssignBlock, true>;
