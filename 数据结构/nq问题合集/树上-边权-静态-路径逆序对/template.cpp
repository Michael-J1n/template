#include "../_common/tree_inversion.hpp"

// 静态 + 路径逆序对，离线莫队
// add_query(u, v)，最后 solve_inversions()
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeStaticInversion<true>;
