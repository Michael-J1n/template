#include "../_common/point_inversion_online.cpp"
#include "../_common/tree_inversion.hpp"

// 单边修改 + 路径逆序对，在线正确版
// set(id, val) / add(id, val)，inversion_count(u, v)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeInversion<PointInversionOnline, true>;
