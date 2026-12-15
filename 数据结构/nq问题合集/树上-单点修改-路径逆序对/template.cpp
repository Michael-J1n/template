#include "../_common/point_inversion_online.cpp"
#include "../_common/tree_inversion.hpp"

// 单点修改 + 路径逆序对，在线正确版
// set(u, val) / add(u, val)，inversion_count(u, v)
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = NqTreeInversion<PointInversionOnline>;
