#pragma once

#include <vector>

namespace nq {

// add(p,delta) on 0-based positions; prefix(end) sums the half-open [0,end).
struct CountFenwick {
    explicit CountFenwick(int n) : data(size_t(n) + 1) {}

    void add(int p, int delta) {
        for (size_t i = size_t(p) + 1; i < data.size(); i += i & -i) data[i] += delta;
    }
    int prefix(int end) const {
        int result = 0;
        for (size_t i = end; i; i &= i - 1) result += data[i];
        return result;
    }

private:
    std::vector<int> data;
};

}  // namespace nq
