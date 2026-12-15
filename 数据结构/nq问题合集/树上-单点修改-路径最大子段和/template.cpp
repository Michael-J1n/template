#include "../_common/max_subarray_point.cpp"
#include "../_common/tree_aggregates.hpp"

// 单点修改 + 路径最大子段和
// NQ(a, edges).set(u, val) / add(u, val)，range_max_subarray(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeMaxSubarray<MaxSubarraySegTree>;
