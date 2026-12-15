#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

namespace nq {

// A monotone stack fits in one mask per endpoint. The sparse table only
// stores winners of whole blocks. One block covers at least log2(n) positions.
template<bool Maximum>
class StaticExtremeIndex {
    static constexpr int width = std::numeric_limits<unsigned>::digits;
    std::vector<unsigned> masks;
    std::vector<int> table;
    int blocks = 0;

    size_t row(int level) const {
        return size_t(level) * (size_t(blocks) + 1) - ((size_t(1) << level) - 1);
    }
    template<class Key>
    static int choose(int a, int b, const Key& key) {
        // The second range ends to the right. On ties its rightmost
        // winner is at least as far right as the first range's winner.
        if constexpr (Maximum) return key(a) > key(b) ? a : b;
        else return key(a) < key(b) ? a : b;
    }
    int block_index(int l, int r) const {
        unsigned candidates = masks[r] & (~0u << (l % width));
        return l - l % width + __builtin_ctz(candidates);
    }

public:
    template<class Key>
    void init(int n, const Key& key) {
        masks.resize(n);
        blocks = n ? (n - 1) / width + 1 : 0;
        int levels = blocks ? width - __builtin_clz(unsigned(blocks)) : 0;
        table.resize(row(levels));
        for (int b = 0; b < blocks; ++b) {
            int l = b * width, len = std::min(width, n - l);
            unsigned mask = 0;
            for (int i = 0; i < len; ++i) {
                auto value = key(l + i);
                while (mask) {
                    int top = width - 1 - __builtin_clz(mask);
                    auto previous = key(l + top);
                    if (Maximum ? previous > value : previous < value) break;
                    mask ^= 1u << top;
                }
                mask |= 1u << i;
                masks[l + i] = mask;
            }
            table[b] = l + __builtin_ctz(mask);
        }
        for (int level = 1; level < levels; ++level) {
            int span = 1 << level, half = span / 2;
            const int* previous = table.data() + row(level - 1);
            int* current = table.data() + row(level);
            for (int i = 0; i <= blocks - span; ++i) {
                current[i] = choose(previous[i], previous[i + half], key);
            }
        }
    }

    template<class Key>
    int index(int l, int r, const Key& key) const {
        if (l == r) return l;
        int first = l / width, last = r / width;
        if (first == last) return block_index(l, r);

        int a = block_index(l, (first + 1) * width - 1);
        int b = block_index(last * width, r);
        int inside = last - first - 1;
        if (inside == 1) a = choose(a, table[first + 1], key);
        if (inside > 1) {
            int level = width - 1 - __builtin_clz(unsigned(inside));
            const int* values = table.data() + row(level);
            a = choose(a, choose(values[first + 1], values[last - (1 << level)], key), key);
        }
        return choose(a, b, key);
    }
};

}  // namespace nq
