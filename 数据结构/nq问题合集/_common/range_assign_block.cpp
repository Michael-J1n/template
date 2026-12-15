#ifndef NQ_RANGE_ASSIGN_BLOCK_CPP
#define NQ_RANGE_ASSIGN_BLOCK_CPP

#include "order_blocks.hpp"
using namespace std;

/*
RangeAssignBlock：区间赋值，支持频率表、众数、distinct、值域计数、kth、下中位数、
mex 及逆序对。下标从 0 开始，区间 [l,r] 两端包含，k 从 1 开始。
整块赋值打标记。访问有标记的块时直接使用统一值，修改边界块时才展开。
修改期望 O(B + n/B)，计数 O(B + (n/B) log B)。
*/

struct RangeAssignBlock : nq::OrderBlocks<true> {
    using nq::OrderBlocks<true>::OrderBlocks;

    void set(int l, int r, ll value) { modify(l, r, value); }
    template<class Ranges>
    void set(const Ranges& intervals, ll value) { modify_ranges(intervals, value); }
};

#endif
