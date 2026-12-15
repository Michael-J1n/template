#include "../_common/point_order.cpp"
#include "../_common/tree_order.hpp"

// 单边修改 + 路径值域在 [vL,vR] 中数个数
// NQ(n, edges, root).set(id, val) / add(id, val)，count_between(u, v, vL, vR)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeOrder<PointRangeOrder, true>;
