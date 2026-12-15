#pragma once

#include <algorithm>
#include <iterator>
#include <vector>
#include "numeric.hpp"

namespace nq {

// Each recursive level merges into the other array, avoiding a copy after the merge.
template<class T>
struct InversionWorkspace {
    std::vector<T> values, scratch;

    ll solve() {
        if (values.size() < 2) return 0;
        ll answer = fast_count(values.begin(), values.end());
        return answer >= 0 ? answer : merge_values();
    }

    ll solve_range(const T* first, const T* last, bool reverse) {
        if (reverse) {
            auto begin = std::make_reverse_iterator(last), end = std::make_reverse_iterator(first);
            ll answer = fast_count(begin, end);
            if (answer >= 0) return answer;
            values.assign(begin, end);
        } else {
            ll answer = fast_count(first, last);
            if (answer >= 0) return answer;
            values.assign(first, last);
        }
        return merge_values();
    }

private:
    template<class Iterator>
    static ll fast_count(Iterator first, Iterator last) {
        if (last - first < 2) return 0;
        if (*first <= last[-1]) {
            if (std::is_sorted(first, last)) return 0;
        } else {
            ll ties = 0;
            auto run = first, it = first + 1;
            for (; it != last && it[-1] >= *it; ++it) {
                if (it[-1] != *it) run = it;
                ties += ll(it - run);
            }
            ll len = last - first;
            if (it == last) return len * (len - 1) / 2 - ties;
        }

        auto second = std::find_if(first + 1, last, [&](const T& x) { return x != *first; });
        if (second == last) return 0;
        auto [low, high] = std::minmax(*first, *second);
        ll greater = *first == high ? second - first : 1;
        ll answer = *first == high ? greater : 0;
        for (++second; second != last; ++second) {
            if (*second == low) answer += greater;
            else if (*second == high) ++greater;
            else return -1;
        }
        return answer;
    }

    ll merge_values() {
        scratch.assign(values.begin(), values.end());
        return merge_count(scratch.data(), values.data(), values.size());
    }


    static ll merge_count(T* src, T* dst, size_t len) {
        if (len <= 24) {
            ll answer = 0;
            for (size_t i = 1; i < len; ++i) {
                T value = dst[i];
                size_t j = i;
                while (j && dst[j - 1] > value) {
                    dst[j] = dst[j - 1];
                    --j;
                }
                dst[j] = value;
                answer += ll(i - j);
            }
            return answer;
        }
        size_t mid = len / 2;
        ll answer = merge_count(dst, src, mid) +
                    merge_count(dst + mid, src + mid, len - mid);
        if (src[mid - 1] <= src[mid]) {
            std::copy_n(src, len, dst);
            return answer;
        }
        size_t l = 0, r = mid;
        while (l < mid && r < len) {
            if (src[l] <= src[r]) *dst++ = src[l++];
            else {
                answer += ll(mid - l);
                *dst++ = src[r++];
            }
        }
        if (l < mid) std::copy(src + l, src + mid, dst);
        else std::copy(src + r, src + len, dst);
        return answer;
    }
};

}  // namespace nq
