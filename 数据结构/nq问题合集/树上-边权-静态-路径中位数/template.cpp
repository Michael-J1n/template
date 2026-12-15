#include "../_common/tree_static_order.hpp"

// 静态 + 路径中位数
// NQ(n, edges, root).median(u, v)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreeStaticOrder<false, true>;
