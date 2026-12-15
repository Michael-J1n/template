#include "../_common/range_assign_block.cpp"
#include "../_common/tree_order.hpp"

// 路径赋值 + 路径 kth 小数
// NQ(a, edges).set(u, v, val)，kth_smallest(u, v, k)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeOrder<RangeAssignBlock>;
