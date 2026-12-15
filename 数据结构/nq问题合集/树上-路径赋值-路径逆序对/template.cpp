#include "../_common/range_assign_block.cpp"
#include "../_common/tree_inversion.hpp"

// 路径赋值 + 路径逆序对
// set(u, v, val)，inversion_count(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeInversion<RangeAssignBlock>;
