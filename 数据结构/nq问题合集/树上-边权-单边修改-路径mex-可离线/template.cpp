#include "../_common/tree_mo.hpp"

// 单边修改 + 路径 mex，可离线带修莫队
// add_update(id, val) / add_query(u, v)，最后 solve_mex()
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = NqTreePathMo<true>;
