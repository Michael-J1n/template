#include "../_common/static_max_subarray.cpp"
#include "../_common/tree_aggregates.hpp"

// 静态 + 路径最大子段和
// NQ(a, edges).range_max_subarray(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeMaxSubarray<StaticMaxSubarray>;
