#include "../_common/point_order.cpp"
#include "../_common/tree_order.hpp"

// 单点修改 + 路径值域在 [vL,vR] 中数个数
// NQ(a, edges).set(u, val) / add(u, val)，count_between(u, v, vL, vR)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeOrder<PointRangeOrder>;
