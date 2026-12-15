#include "../_common/tree_mo.hpp"

// 单点修改 + 路径 mex，可离线带修莫队
// add_update(u, val) / add_query(u, v)，最后 solve_mex()
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = TreePathMo;
