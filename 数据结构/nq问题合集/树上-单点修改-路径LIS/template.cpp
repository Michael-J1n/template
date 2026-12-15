#include "../_common/tree_path_lis.hpp"

// 单点修改，查询 u -> v 的严格 LIS 长度，节点编号 1..n。
// NQ(values, edges, root).set(u, val) / add(u, d)，path_lis(u, v)
using NQ = nq::DynamicTreePathLIS;
