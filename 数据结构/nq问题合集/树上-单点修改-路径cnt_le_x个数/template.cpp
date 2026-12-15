#include "../_common/point_order.cpp"
#include "../_common/tree_order.hpp"

// 单点修改 + 路径 cnt[<=x] 个数
// NQ(a, edges).set(u, val) / add(u, val)，count_le(u, v, x)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeOrder<PointRangeOrder>;
