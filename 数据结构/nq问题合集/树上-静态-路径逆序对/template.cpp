#include "../_common/tree_inversion.hpp"

// 静态 + 路径逆序对，离线莫队
// add_query(u, v)，最后 solve_inversions()
// a[1..n] 为点权，edges 为无向边。路径包含两端点，按 u→v 排序。
using NQ = TreeStaticInversion;
