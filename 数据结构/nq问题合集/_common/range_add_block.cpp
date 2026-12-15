#ifndef NQ_RANGE_ADD_BLOCK_CPP
#define NQ_RANGE_ADD_BLOCK_CPP

#include "order_blocks.hpp"
using namespace std;

/*
RangeAddBlock：区间加，支持频率表、众数、distinct、值域计数、kth、下中位数、
mex、逆序对及区间和。下标从 0 开始，区间 [l,r] 两端包含，k 从 1 开始。
块内维护排序位置与频次前缀。整块加维护标记，边界块线性归并。
修改期望 O(B + n/B)，计数 O(B + (n/B) log B)。
*/

struct RangeAddBlock : nq::OrderBlocks<false> {
    using nq::OrderBlocks<false>::OrderBlocks;

    void add(int l, int r, ll value) { modify(l, r, value); }
    template<class Ranges>
    void add(const Ranges& intervals, ll value) { modify_ranges(intervals, value); }
    ll range_sum(int l, int r) const { return sum_range(l, r); }
};

#endif
