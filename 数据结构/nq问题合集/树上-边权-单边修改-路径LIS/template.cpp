#include "../_common/tree_path_lis.hpp"

// 单边修改，查询 u -> v 的严格 LIS 长度，节点编号 1..n。
// NQ(n, edges, root).set(id, val) / add(id, d)，path_lis(u, v)
// edges 按输入顺序存 (u,v,w)，边号从 1 开始。路径只取经过的边，顺序为 u 到 v。
using NQ = nq::NqDynamicTreePathLIS<true>;
