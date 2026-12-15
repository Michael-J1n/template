#include "../_common/point_frq.cpp"
#include "../_common/tree_frequency.hpp"

// 单点修改 + 路径不同值个数
// NQ(a, edges).set(u, val) / add(u, val)，distinct(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeFrequency<PointRangeFrq>;
