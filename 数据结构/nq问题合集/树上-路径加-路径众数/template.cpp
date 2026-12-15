#include "../_common/range_add_block.cpp"
#include "../_common/tree_frequency.hpp"

// 路径加 + 路径众数
// NQ(a, edges).add(u, v, val)，mode(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeFrequency<RangeAddBlock>;
