#include "../_common/tree_mo.hpp"

// 静态 + 路径不同值个数
// NQ(n, edges, root).add_query(u, v)，最后 solve_distinct()
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreePathMo<true, false>;
