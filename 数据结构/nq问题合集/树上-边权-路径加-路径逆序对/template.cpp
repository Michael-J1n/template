#include "../_common/range_add_block.cpp"
#include "../_common/tree_inversion.hpp"

// 路径加 + 路径逆序对
// add(u, v, val)，inversion_count(u, v)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeInversion<RangeAddBlock, true>;
