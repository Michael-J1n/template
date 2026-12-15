#include "../_common/static_basic.cpp"
#include "../_common/tree_aggregates.hpp"

// 静态 + 路径和/mx/mn/gcd
// NQ(n, edges, root).range_sum/range_max/range_min/range_gcd(u, v)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeBasic<StaticRangeBasic, true, false>;
