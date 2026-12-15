#include "../_common/tree_mo.hpp"

// 静态 + 路径频率表维护
// NQ(a, edges).add_query(u, v)，最后 solve_tables()
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = TreePathMo;
