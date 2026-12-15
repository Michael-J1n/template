#include "../_common/static_basic.cpp"
#include "../_common/tree_aggregates.hpp"

// 静态 + 路径和/mx/mn/gcd
// NQ(a, edges).range_sum/range_max/range_min/range_gcd(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeBasic<StaticRangeBasic>;
