#include "../_common/point_basic.cpp"
#include "../_common/tree_aggregates.hpp"

// 单点修改 + 路径和/mx/mn/gcd
// NQ(a, edges).set(u, val) / add(u, val)，query(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeBasic<PointRangeBasic>;
