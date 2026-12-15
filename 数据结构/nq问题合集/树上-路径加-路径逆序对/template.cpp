#include "../_common/range_add_block.cpp"
#include "../_common/tree_inversion.hpp"

// 路径加 + 路径逆序对
// add(u, v, val)，inversion_count(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeInversion<RangeAddBlock>;
