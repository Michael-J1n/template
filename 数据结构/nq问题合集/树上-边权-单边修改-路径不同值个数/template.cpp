#include "../_common/point_frq.cpp"
#include "../_common/tree_frequency.hpp"

// 单边修改 + 路径不同值个数
// NQ(n, edges, root).set(id, val) / add(id, val)，distinct(u, v)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeFrequency<PointRangeFrq, true>;
