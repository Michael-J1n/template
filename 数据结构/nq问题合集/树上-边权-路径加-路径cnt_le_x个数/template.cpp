#include "../_common/range_add_block.cpp"
#include "../_common/tree_order.hpp"

// 路径加 + 路径 cnt[<=x] 个数
// NQ(n, edges, root).add(u, v, val)，count_le(u, v, x)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeOrder<RangeAddBlock, true>;
