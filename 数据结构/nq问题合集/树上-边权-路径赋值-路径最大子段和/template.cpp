#include "../_common/max_subarray_assign.cpp"
#include "../_common/tree_aggregates.hpp"

// 路径赋值 + 路径最大子段和
// NQ(n, edges, root).set(u, v, val)，range_max_subarray(u, v)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeMaxSubarray<RangeAssignMaxSubarray, true>;
