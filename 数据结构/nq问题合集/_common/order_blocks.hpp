#ifndef NQ_ORDER_BLOCKS_HPP
#define NQ_ORDER_BLOCKS_HPP

#include <bits/stdc++.h>
#include "frequency_counter.hpp"
#include "inversion_count.hpp"
#include "inversion_runs.hpp"
#include "numeric.hpp"

namespace nq {

template<bool Assign>
class OrderBlocks {
public:
    using ll = long long;
    using Hash = Hash64;
    using Freq = std::unordered_map<ll, int, Hash>;

    int n = 0, B = 1, m = 0;

    OrderBlocks() = default;
    OrderBlocks(const std::vector<ll>& nums) { init(nums); }
    OrderBlocks(const std::vector<ll>& nums, int block_size) { init(nums, block_size); }

    void init(const std::vector<ll>& nums) {
        init(nums, 1 + int(std::sqrt(double(index_size(nums.size())))));
    }

    void init(const std::vector<ll>& nums, int block_size) {
        n = index_size(nums.size());
        a = nums;
        B = std::clamp(block_size, 1, std::min(std::max(n, 1), int(UINT16_MAX)));
        m = n ? 1 + (n - 1) / B : 0;
        blocks.clear();
        blocks.resize(m);
        order.resize(n);
        scratch.resize(B);
        counts = {};
        seen.clear();
        stamp = 0;
        ll domain_low = LLONG_MAX, domain_high = LLONG_MIN;
        for (int b = 0; b < m; ++b) {
            int start = L(b);
            auto first = order.begin() + start, last = first + len(b);
            auto data = a.data() + start;
            std::iota(first, last, 0);
            auto less = [&](int p, int q) { return data[p] < data[q]; };
            if (!std::is_sorted(first, last, less)) std::sort(first, last, less);
            auto distinct = size_t(1);
            for (auto p = first + 1; p != last; ++p) distinct += data[p[-1]] != data[*p];
            Block& block = blocks[b];
            block.keys.reserve(distinct);
            block.ends.reserve(distinct);
            rebuild(b);
            if constexpr (Assign) {
                domain_low = std::min(domain_low, block.minimum);
                domain_high = std::max(domain_high, block.maximum);
            }
        }
        assigned_low = domain_low;
        assigned_high = domain_high;
    }

    int id(int p) const { return p / B; }
    int L(int b) const { return b * B; }
    int len(int b) const { return std::min(B, n - L(b)); }
    int R(int b) const { return L(b) + len(b) - 1; }

    ll at(int p) const {
        if (p < 0 || p >= n) return 0;
        const Block& block = blocks[id(p)];
        if constexpr (Assign) return block.assigned ? block.minimum : a[p];
        else return actual(a[p], block.shift);
    }

    template<class Emit>
    void for_each_value(int l, int r, Emit&& emit) const {
        if (!normalize(l, r)) return;
        auto part = [&](int b, int first, int last) {
            const Block& block = blocks[b];
            if (uniform(block)) {
                ll value = smallest(block);
                for (int p = first; p <= last; ++p) emit(value);
            } else {
                for (int p = first; p <= last; ++p) emit(actual(a[p], block.shift));
            }
        };
        slices(l, r, part, [&](int b) { part(b, L(b), R(b)); });
    }

    // Full blocks emit one entry per distinct value. Values may repeat between slices.
    template<class Emit>
    void visit_frequencies(int l, int r, Emit&& emit) const {
        if (!normalize(l, r)) return;
        auto part = [&](int b, int first, int last) {
            const Block& block = blocks[b];
            if (uniform(block)) emit(smallest(block), last - first + 1);
            else for (int p = first; p <= last; ++p) emit(actual(a[p], block.shift), 1);
        };
        auto full = [&](int b) {
            const Block& block = blocks[b];
            if (uniform(block)) {
                emit(smallest(block), len(b));
                return;
            }
            int before = 0;
            for (size_t j = 0; j < block.keys.size(); ++j) {
                emit(actual(block.keys[j], block.shift), block.ends[j] - before);
                before = block.ends[j];
            }
        };
        slices(l, r, part, full);
    }

    Freq freq(int l, int r) const {
        Freq result;
        result.reserve(freq_hint(l, r));
        visit_frequencies(l, r, [&](ll value, int count) { result[value] += count; });
        return result;
    }

    int distinct(int l, int r) const {
        if (!normalize(l, r)) return 0;
        int b = id(l);
        if (b == id(r)) {
            if (uniform(blocks[b])) return 1;
            if (l == L(b) && r == R(b)) return int(blocks[b].keys.size());
        }
        counts.clear();
        visit_frequencies(l, r, [&](ll value, int) { counts.add(value); });
        return counts.size();
    }

    std::pair<ll, int> mode_pair(int l, int r) const {
        if (!normalize(l, r)) return {};
        int b = id(l);
        const Block& block = blocks[b];
        if (b == id(r)) {
            if (uniform(block)) return {block.minimum, r - l + 1};
            if (l == L(b) && r == R(b)) {
                int p = block.mode;
                return {actual(block.keys[p], block.shift), block.ends[p] - before(block, p)};
            }
        }
        counts.clear();
        std::pair<ll, int> best{};
        visit_frequencies(l, r, [&](ll value, int amount) {
            int count = counts.add(value, amount);
            if (count > best.second || (count == best.second && value < best.first)) best = {value, count};
        });
        return best;
    }

    ll mode(int l, int r) const { return mode_pair(l, r).first; }

    int count_eq(int l, int r, ll x) const {
        if (!normalize(l, r)) return 0;
        int result = 0;
        auto part = [&](int b, int first, int last) {
            const Block& block = blocks[b];
            if (uniform(block)) {
                if (smallest(block) == x) result += last - first + 1;
                return;
            }
            if (x < smallest(block) || x > largest(block)) return;
            ll key = actual(x, ull(0) - block.shift);
            for (int p = first; p <= last; ++p) result += a[p] == key;
        };
        auto full = [&](int b) {
            const Block& block = blocks[b];
            if (uniform(block)) {
                if (smallest(block) == x) result += len(b);
                return;
            }
            if (x < smallest(block) || x > largest(block)) return;
            ll key = actual(x, ull(0) - block.shift);
            size_t slot = lookup_slot(block, key);
            int j = int(block.lookup[slot]) - 1;
            if (j >= 0) result += block.ends[j] - before(block, size_t(j));
        };
        slices(l, r, part, full);
        return result;
    }

    int count_le(int l, int r, ll x) const { return count_threshold<true>(l, r, x); }
    int count_lt(int l, int r, ll x) const { return count_threshold<false>(l, r, x); }
    int count_less(int l, int r, ll x) const { return count_lt(l, r, x); }

    int count_between(int l, int r, ll lo, ll hi) const {
        if (lo > hi || !normalize(l, r)) return 0;
        if (lo == hi) return count_eq(l, r, lo);
        int result = 0;
        auto part = [&](int b, int first, int last) {
            const Block& block = blocks[b];
            ll mn = smallest(block), mx = largest(block);
            if (lo <= mn && mx <= hi) {
                result += last - first + 1;
            } else if (lo <= mx && mn <= hi) {
                auto [low, high] = clipped_keys(block, lo, hi, mn, mx);
                for (int p = first; p <= last; ++p) result += low <= a[p] && a[p] <= high;
            }
        };
        auto full = [&](int b) {
            const Block& block = blocks[b];
            ll mn = smallest(block), mx = largest(block);
            if (lo <= mn && mx <= hi) {
                result += len(b);
            } else if (lo <= mx && mn <= hi) {
                auto [low, high] = clipped_keys(block, lo, hi, mn, mx);
                const ll* keys = block.keys.data();
                size_t first = bound<false>(keys, 0, block.keys.size(), low);
                size_t last = bound<true>(keys, first, block.keys.size(), high);
                result += before(block, last) - before(block, first);
            }
        };
        slices(l, r, part, full);
        return result;
    }

    std::pair<ll, ll> range_minmax(int l, int r) const {
        ll mn = LLONG_MAX, mx = LLONG_MIN;
        if (!normalize(l, r)) return {mn, mx};
        auto touch = [&](ll value) {
            mn = std::min(mn, value);
            mx = std::max(mx, value);
        };
        auto part = [&](int b, int first, int last) {
            const Block& block = blocks[b];
            if (uniform(block)) {
                touch(smallest(block));
            } else {
                auto bounds = std::minmax_element(a.begin() + first, a.begin() + last + 1);
                mn = std::min(mn, actual(*bounds.first, block.shift));
                mx = std::max(mx, actual(*bounds.second, block.shift));
            }
        };
        auto full = [&](int b) {
            const Block& block = blocks[b];
            mn = std::min(mn, smallest(block));
            mx = std::max(mx, largest(block));
        };
        slices(l, r, part, full);
        return {mn, mx};
    }

    ll kth_smallest(int l, int r, int k) const {
        if (!normalize(l, r)) return 0;
        int size = r - l + 1;
        if (k < 1 || k > size) return 0;
        if (k == 1 || k == size) {
            auto [mn, mx] = range_minmax(l, r);
            return k == 1 ? mn : mx;
        }
        if (id(l) == id(r)) {
            int b = id(l);
            if (uniform(blocks[b]) || (l == L(b) && r == R(b))) return full_slice(b, size).kth(k);
        }
        if (size <= small_query) {
            std::array<ll, small_query> values;
            int used = 0;
            for_each_value(l, r, [&](ll value) { values[used++] = value; });
            return select_small(values, used, k);
        }
        if constexpr (Assign) {
            if (ull(assigned_high) - ull(assigned_low) < 256 &&
                freq_hint(l, r) <= 64 + 8 * (id(r) - id(l) + 1)) {
                // A small domain with few runs can answer kth in one frequency pass.
                std::array<int, 256> counts{};
                visit_frequencies(l, r, [&](ll value, int count) {
                    counts[ull(value) - ull(assigned_low)] += count;
                });
                size_t j = 0;
                while (k > counts[j]) k -= counts[j++];
                return assigned_low + ll(j);
            }
        }

        Selection search;
        search.parts.reserve(size_t(id(r) - id(l) + 1));
        search.edges.reserve(std::min(size, 2 * B));
        append_slices(l, r, search);
        return select(search, k, size);
    }

    template<class Ranges>
    ll kth_smallest(const Ranges& intervals, int k) const {
        if (k < 1) return 0;
        std::array<ll, small_query> values;
        int used = 0;
        Selection search;
        ll size = 0;
        for (auto [l, r] : intervals) {
            if (!normalize(l, r)) continue;
            size += r - l + 1;
            if (size <= small_query) {
                for_each_value(l, r, [&](ll value) { values[used++] = value; });
            } else {
                if (used) {
                    search.edges.assign(values.begin(), values.begin() + used);
                    used = 0;
                }
                append_slices(l, r, search);
            }
        }
        if (k > size) return 0;
        if (size <= small_query) return select_small(values, used, k);
        return select(search, k, size);
    }

    ll kth_largest(int l, int r, int k) const {
        if (!normalize(l, r)) return 0;
        int size = r - l + 1;
        if (k < 1 || k > size) return 0;
        return kth_smallest(l, r, size - k + 1);
    }

    ll median(int l, int r) const {
        if (!normalize(l, r)) return 0;
        int size = r - l + 1;
        return kth_smallest(l, r, size / 2 + size % 2);
    }

    int mex(int l, int r) const {
        return mex(std::array{std::pair{l, r}});
    }

    template<class Ranges>
    int mex(const Ranges& ranges) const {
        int size = 0;
        for (auto [l, r] : ranges) if (normalize(l, r)) size += r - l + 1;
        if (!size) return 0;
        int small = std::min(size, 64);
        uint64_t bits = 0;
        for (auto [l, r] : ranges) visit_mex(l, r, 0, small, [&](ll x) { bits |= uint64_t(1) << x; });
        if (bits != ~uint64_t(0)) return __builtin_ctzll(~bits);
        if (size == small) return size;

        if (seen.size() < size_t(size - small)) seen.resize(size - small);
        if (++stamp == 0) {
            std::fill(seen.begin(), seen.end(), 0);
            ++stamp;
        }
        for (auto [l, r] : ranges) visit_mex(l, r, small, size, [&](ll x) { seen[size_t(x - small)] = stamp; });
        int result = small;
        while (result < size && seen[result - small] == stamp) ++result;
        return result;
    }

    ll inversion_count(int l, int r, bool reverse = false) const {
        return inversion_count(std::array{Directed{l, r, reverse}});
    }

    template<class Ranges>
    ll inversion_count(const Ranges& ordered) const {
        int size = 0, emitted = 0, segments = 0;
        for (auto part : ordered) {
            if (!normalize(part.l, part.r)) continue;
            size += part.r - part.l + 1;
            emitted += freq_hint(part.l, part.r);
            ++segments;
        }
        if (size < 2) return 0;

        if (segments == 1) {
            for (auto part : ordered) {
                if (!normalize(part.l, part.r)) continue;
                int b = id(part.l);
                if (b == id(part.r)) {
                    if (uniform(blocks[b])) return 0;
                    if (part.l == L(b) && part.r == R(b)) return block_inversions(b, part.reverse);
                }
                if (emitted <= 2 * (id(part.r) - b + 1)) {
                    auto [mn, mx] = range_minmax(part.l, part.r);
                    if (mn == mx) return 0;
                }
                break;
            }
        }
        if (size >= 2 * B && ll(emitted) * 2 <= size) {
            inversion_runs.clear();
            ll answer = 0;
            for (auto part : ordered) {
                if (!normalize(part.l, part.r)) continue;
                auto append = [&](int b) {
                    int l = std::max(part.l, L(b)), r = std::min(part.r, R(b));
                    answer += append_inversion_run(b, l, r, part.reverse);
                };
                if (part.reverse) for (int b = id(part.r); b >= id(part.l); --b) append(b);
                else for (int b = id(part.l); b <= id(part.r); ++b) append(b);
            }
            return answer + inversion_runs.solve();
        }
        auto& values = inversions.values;
        values.clear();
        values.reserve(size);
        for (auto part : ordered) {
            size_t start = values.size();
            for_each_value(part.l, part.r, [&](ll value) { values.push_back(value); });
            if (part.reverse) std::reverse(values.begin() + start, values.end());
        }
        return inversions.solve();
    }

protected:
    void modify(int l, int r, ll value) {
        if (!normalize(l, r) || (!Assign && value == 0)) return;
        expand_domain(value);
        slices(l, r, [&](int b, int first, int last) { modify_part(b, first, last, value); },
                     [&](int b) { modify_full(b, value); });
    }

    template<class Ranges>
    void modify_ranges(const Ranges& intervals, ll value) {
        if (!Assign && !value) return;
        ranges.clear();
        for (auto [l, r] : intervals) if (normalize(l, r)) ranges.emplace_back(l, r);
        if (ranges.empty()) return;
        if (ranges.size() == 1) {
            modify(ranges[0].first, ranges[0].second, value);
            return;
        }
        expand_domain(value);
        std::sort(ranges.begin(), ranges.end());
        int current = -1;
        auto flush = [&] {
            if (fragments.empty()) return;
            if (fragments.size() == 1) modify_part(current, fragments[0].first, fragments[0].second, value);
            else modify_fragments(current, value);
            fragments.clear();
        };
        for (size_t i = 0; i < ranges.size();) {
            auto [l, r] = ranges[i++];
            while (i < ranges.size() && ranges[i].first <= r + 1) r = std::max(r, ranges[i++].second);
            slices(l, r, [&](int b, int first, int last) {
                if (b != current) flush(), current = b;
                fragments.emplace_back(first, last);
            }, [&](int b) {
                flush();
                modify_full(b, value);
            });
        }
        flush();
    }

    ll sum_range(int l, int r) const {
        static_assert(!Assign);
        if (!normalize(l, r)) return 0;
        ull sum = 0;
        auto part = [&](int b, int first, int last) {
            for (int p = first; p <= last; ++p) sum += ull(a[p]);
            sum += blocks[b].shift * ull(last - first + 1);
        };
        auto full = [&](int b) { sum += blocks[b].sum + blocks[b].shift * ull(len(b)); };
        slices(l, r, part, full);
        return from_bits(sum);
    }

private:
    template<class Emit>
    void visit_mex(int l, int r, int low, int high, Emit&& emit) const {
        if (!normalize(l, r)) return;
        auto slice = [&](int b, int first, int last, bool full) {
            const Block& block = blocks[b];
            ll mn = smallest(block), mx = largest(block);
            if (mx < low || mn >= high) return;
            if (mn == mx) {
                emit(mn);
                return;
            }
            auto [lo, hi] = clipped_keys(block, low, high - 1, mn, mx);
            if (full) {
                const ll* keys = block.keys.data();
                size_t start = lo == keys[0] ? 0 : bound<false>(keys, 0, block.keys.size(), lo);
                size_t end = hi == block.keys.back() ? block.keys.size()
                             : bound<true>(keys, start, block.keys.size(), hi);
                for (size_t j = start; j < end; ++j) emit(actual(keys[j], block.shift));
            } else {
                for (int p = first; p <= last; ++p) {
                    ll x = a[p];
                    if (lo <= x && x <= hi) emit(actual(x, block.shift));
                }
            }
        };
        slices(l, r, [&](int b, int first, int last) { slice(b, first, last, false); },
                     [&](int b) { slice(b, L(b), R(b), true); });
    }

    // 块内位置、名次和累计次数均可用 16 位。
    using BlockIndex = uint16_t;
    static constexpr int small_query = 64;

    struct Block {
        ll minimum = 0, maximum = 0;
        ull shift = 0, sum = 0;
        mutable ll inversions = -1;
        std::vector<ll> keys;
        std::vector<BlockIndex> ends, lookup;
        BlockIndex mode = 0;
        bool assigned = false;
    };

    struct Directed {
        int l, r;
        bool reverse;
    };

    struct SortedSlice {
        const ll* keys;
        const BlockIndex* ends;
        size_t first, last, cut = 0;
        int repeat = 1;
        ull shift = 0;

        ll value(size_t pos) const { return actual(keys[pos], shift); }

        ll before(size_t pos) const {
            if (ends) return pos ? ends[pos - 1] : 0;
            return ll(pos) * repeat;
        }

        size_t split(ll x) const {
            if (x < value(first)) return first;
            if (x >= value(last - 1)) return last;
            ll key = actual(x, ull(0) - shift);
            return bound<true>(keys, first, last, key);
        }

        ll kth(int k) const {
            if (!ends) return value(first + size_t((k - 1) / repeat));
            auto at = std::lower_bound(ends + first, ends + last, before(first) + k);
            return value(at - ends);
        }
    };

    struct Selection {
        std::vector<ll> edges;
        std::vector<SortedSlice> parts;
    };

    std::vector<ll> a;
    std::vector<BlockIndex> order, scratch;
    std::vector<Block> blocks;
    std::vector<std::pair<int, int>> ranges, fragments;
    std::vector<unsigned char> changed;
    mutable FrequencyCounter counts;
    ll assigned_low = LLONG_MAX, assigned_high = LLONG_MIN;
    mutable std::vector<uint32_t> seen;
    mutable uint32_t stamp = 0;
    mutable InversionWorkspace<ll> inversions;
    mutable InversionRuns inversion_runs;

    static ll actual(ll value, ull shift) {
        if constexpr (Assign) return value;
        else return from_bits(ull(value) + shift);
    }

    static bool uniform(const Block& block) { return block.minimum == block.maximum; }

    static ll pairs(int count) { return ll(count) * (count - 1) / 2; }

    ll block_inversions(int b, bool reverse) const {
        const Block& block = blocks[b];
        if (uniform(block)) return 0;
        if (block.inversions < 0) {
            auto& values = inversions.values;
            values.assign(a.begin() + L(b), a.begin() + R(b) + 1);
            block.inversions = inversions.solve();
        }
        if (!reverse) return block.inversions;
        ll different = pairs(len(b));
        int prev = 0;
        for (int end : block.ends) {
            different -= pairs(end - prev);
            prev = end;
        }
        return different - block.inversions;
    }

    ll append_inversion_run(int b, int l, int r, bool reverse) const {
        const Block& block = blocks[b];
        int size = r - l + 1;
        ll answer = 0;
        if (uniform(block)) {
            inversion_runs.add(block.minimum, size);
        } else if (l == L(b) && r == R(b)) {
            answer = block_inversions(b, reverse);
            int prev = 0;
            for (size_t j = 0; j < block.keys.size(); ++j) {
                inversion_runs.add(actual(block.keys[j], block.shift), block.ends[j] - prev);
                prev = block.ends[j];
            }
        } else {
            auto& values = inversions.values;
            values.assign(a.begin() + l, a.begin() + r + 1);
            if (reverse) std::reverse(values.begin(), values.end());
            answer = inversions.solve();
            if (!std::is_sorted(values.begin(), values.end())) std::sort(values.begin(), values.end());
            size_t i = 0;
            while (i < values.size()) {
                ll key = values[i];
                size_t j = i + 1;
                while (j < values.size() && values[j] == key) ++j;
                inversion_runs.add(actual(key, block.shift), int(j - i));
                i = j;
            }
        }
        inversion_runs.end_run(size);
        return answer;
    }

    static ll smallest(const Block& block) { return block.minimum; }

    static ll largest(const Block& block) { return block.maximum; }

    static int before(const Block& block, size_t key) { return key ? block.ends[key - 1] : 0; }

    template<bool Inclusive>
    static size_t bound(const ll* keys, size_t first, size_t last, ll x) {
        size_t length = last - first;
        if (length == 0) return first;
        auto accepts = [&](ll value) { return Inclusive ? value <= x : value < x; };
        while (length > 1) {
            size_t half = length / 2;
            first += accepts(keys[first + half - 1]) ? half : 0;
            length -= half;
        }
        return first + accepts(keys[first]);
    }

    static std::pair<ll, ll> clipped_keys(const Block& block, ll lo, ll hi, ll mn, ll mx) {
        ull inverse = ull(0) - block.shift;
        // Both translated bounds lie between the stored minimum and maximum.
        return {actual(std::max(lo, mn), inverse), actual(std::min(hi, mx), inverse)};
    }

    bool normalize(int& l, int& r) const {
        l = std::max(l, 0);
        r = std::min(r, n - 1);
        return l <= r;
    }

    template<class Part, class Full>
    void slices(int l, int r, Part&& part, Full&& full) const {
        int first = id(l), last = id(r);
        if (first == last) {
            if (l == L(first) && r == R(last)) full(first);
            else part(first, l, r);
            return;
        }
        if (l != L(first)) {
            part(first, l, R(first));
            ++first;
        }
        bool tail = r != R(last);
        for (int b = first, end = last + 1 - tail; b < end; ++b) full(b);
        if (tail) part(last, L(last), r);
    }

    int freq_hint(int l, int r) const {
        if (!normalize(l, r)) return 0;
        int result = 0;
        slices(l, r, [&](int b, int first, int last) {
            result += uniform(blocks[b]) ? 1 : last - first + 1;
        }, [&](int b) {
            result += uniform(blocks[b]) ? 1 : static_cast<int>(blocks[b].keys.size());
        });
        return result;
    }

    static size_t lookup_slot(const Block& block, ll key) {
        size_t mask = block.lookup.size() - 1;
        size_t slot = Hash{}(key) & mask;
        while (block.lookup[slot] && block.keys[block.lookup[slot] - 1] != key) {
            slot = (slot + 1) & mask;
        }
        return slot;
    }

    void rebuild(int b) {
        Block& block = blocks[b];
        block.keys.clear();
        block.ends.clear();
        block.sum = 0;
        int first = L(b);
        int length = len(b);
        for (int j = 0; j < length; ++j) {
            ll value = a[first + order[first + j]];
            if constexpr (!Assign) block.sum += ull(value);
            if (block.keys.empty() || block.keys.back() != value) {
                block.keys.push_back(value);
                block.ends.push_back(BlockIndex(j + 1));
            } else {
                block.ends.back() = BlockIndex(j + 1);
            }
        }
        refresh(block);
    }

    static void refresh(Block& block) {
        block.minimum = actual(block.keys.front(), block.shift);
        block.maximum = actual(block.keys.back(), block.shift);
        block.mode = 0;
        block.inversions = -1;
        if (block.keys.size() == 1) return;
        size_t capacity = 1;
        while (capacity < 2 * block.keys.size()) capacity *= 2;
        block.lookup.assign(capacity, 0);
        size_t mask = capacity - 1;
        int prev = 0, best = 0;
        for (size_t j = 0; j < block.keys.size(); ++j) {
            size_t slot = Hash{}(block.keys[j]) & mask;
            while (block.lookup[slot]) slot = (slot + 1) & mask;
            block.lookup[slot] = BlockIndex(j + 1);
            int count = block.ends[j] - prev;
            if (count > best) best = count, block.mode = BlockIndex(j);
            prev = block.ends[j];
        }
    }

    void split_uniform(Block& block, int first, int past, int l, int r, ll old, ll value) {
        // Both runs are constant, so write their positions and counts directly.
        auto out = order.begin() + first;
        int changed = r - l + 1, unchanged = past - first - changed;
        if (value < old) {
            std::iota(out, out + changed, l - first);
            std::iota(out + changed, out + changed + (l - first), 0);
            std::iota(out + changed + (l - first), order.begin() + past, r + 1 - first);
            block.keys = {value, old};
            block.ends = {BlockIndex(changed), BlockIndex(past - first)};
        } else {
            std::iota(out, out + (l - first), 0);
            std::iota(out + (l - first), out + unchanged, r + 1 - first);
            std::iota(out + unchanged, order.begin() + past, l - first);
            block.keys = {old, value};
            block.ends = {BlockIndex(unchanged), BlockIndex(past - first)};
        }
        if constexpr (!Assign) block.sum = ull(old) * ull(unchanged) + ull(value) * ull(changed);
        refresh(block);
    }

    void expand_domain(ll value) {
        if constexpr (Assign) {
            assigned_low = std::min(assigned_low, value);
            assigned_high = std::max(assigned_high, value);
        }
    }

    void modify_full(int b, ll value) {
        Block& block = blocks[b];
        if constexpr (Assign) {
            block.assigned = true;
            block.minimum = block.maximum = value;
        } else {
            block.shift += ull(value);
            block.minimum = actual(block.minimum, ull(value));
            block.maximum = actual(block.maximum, ull(value));
        }
    }

    void prepare_add(Block& block, int first, int past, ll value) {
        if (block.shift && (value > 0 ? block.keys.back() > LLONG_MAX - value
                                      : block.keys.front() < LLONG_MIN - value)) {
            for (int p = first; p < past; ++p) a[p] = actual(a[p], block.shift);
            block.shift = 0;
        }
    }

    // 同一物理块的多个路径碎片共享一次归并。
    void modify_fragments(int b, ll value) {
        Block& block = blocks[b];
        int first = L(b), past = R(b) + 1;
        if constexpr (Assign) {
            if (uniform(block) && block.minimum == value) return;
            if (block.assigned) {
                std::fill(a.begin() + first, a.begin() + past, block.minimum);
                block.assigned = false;
            }
        } else prepare_add(block, first, past, value);
        changed.assign(past - first, 0);
        for (auto [l, r] : fragments) {
            std::fill(changed.begin() + (l - first), changed.begin() + (r - first + 1), 1);
            if constexpr (Assign) std::fill(a.begin() + l, a.begin() + r + 1, value);
            else for (int p = l; p <= r; ++p) a[p] += value;
        }
        reorder(b, [&](int p) { return changed[p]; });
    }

    template<class In>
    void reorder(int b, In&& updated) {
        int first = L(b), length = len(b), kept = 0, changed_count = length;
        for (int j = first; j < first + length; ++j) {
            BlockIndex p = order[j];
            if (updated(p)) scratch[--changed_count] = p;
            else scratch[kept++] = p;
        }
        std::merge(scratch.begin(), scratch.begin() + kept,
                   std::make_reverse_iterator(scratch.begin() + length),
                   std::make_reverse_iterator(scratch.begin() + changed_count),
                   order.begin() + first, [&](int p, int q) { return a[first + p] < a[first + q]; });
        rebuild(b);
    }

    void modify_part(int b, int l, int r, ll value) {
        Block& block = blocks[b];
        int first = L(b), length = len(b), past = first + length;
        if constexpr (Assign) {
            if (uniform(block)) {
                if (block.minimum == value) return;
                if (block.assigned) {
                    std::fill(a.begin() + first, a.begin() + l, block.minimum);
                    std::fill(a.begin() + r + 1, a.begin() + past, block.minimum);
                    block.assigned = false;
                }
                std::fill(a.begin() + l, a.begin() + r + 1, value);
                split_uniform(block, first, past, l, r, block.minimum, value);
                return;
            }
        } else {
            prepare_add(block, first, past, value);
            if (uniform(block)) {
                ll old = a[l], next = old + value;
                std::fill(a.begin() + l, a.begin() + r + 1, next);
                split_uniform(block, first, past, l, r, old, next);
                return;
            }
        }

        if (l == r) {
            ll old = a[l], next = Assign ? value : old + value;
            if (next == old) return;
            auto begin = order.begin() + first, end = order.begin() + past;
            int offset = l - first;
            auto at = std::find(begin, end, offset);
            auto less = [&](int p, ll x) { return a[first + p] < x; };
            if (next < old) {
                auto target = std::lower_bound(begin, at, next, less);
                std::move_backward(target, at, at + 1);
                *target = BlockIndex(offset);
            } else {
                auto target = std::lower_bound(at + 1, end, next, less);
                std::move(at + 1, target, at);
                *(target - 1) = BlockIndex(offset);
            }
            a[l] = next;
            rebuild(b);
            return;
        }

        if constexpr (Assign) std::fill(a.begin() + l, a.begin() + r + 1, value);
        else for (int p = l; p <= r; ++p) a[p] += value;

        reorder(b, [&](int p) { return l - first <= p && p <= r - first; });
    }

    template<bool Inclusive>
    int count_threshold(int l, int r, ll x) const {
        if (!normalize(l, r)) return 0;
        auto accepts = [&](ll value) { return Inclusive ? value <= x : value < x; };
        int result = 0;
        auto part = [&](int b, int first, int last) {
            const Block& block = blocks[b];
            if (accepts(largest(block))) {
                result += last - first + 1;
            } else if (accepts(smallest(block))) {
                ll key = actual(x, ull(0) - block.shift);
                for (int p = first; p <= last; ++p) {
                    result += Inclusive ? a[p] <= key : a[p] < key;
                }
            }
        };
        auto full = [&](int b) {
            const Block& block = blocks[b];
            if (accepts(largest(block))) {
                result += len(b);
            } else if (accepts(smallest(block))) {
                ll key = actual(x, ull(0) - block.shift);
                result += before(block, bound<Inclusive>(block.keys.data(), 0, block.keys.size(), key));
            }
        };
        slices(l, r, part, full);
        return result;
    }

    SortedSlice full_slice(int b, int size) const {
        const Block& block = blocks[b];
        if (uniform(block)) return {&block.minimum, nullptr, 0, 1, 0, size, 0};
        return {block.keys.data(), block.ends.data(), 0, block.keys.size(), 0, 1, block.shift};
    }

    void append_slices(int l, int r, Selection& search) const {
        auto part = [&](int b, int first, int last) {
            const Block& block = blocks[b];
            if (uniform(block)) {
                search.parts.push_back(full_slice(b, last - first + 1));
            } else {
                for (int p = first; p <= last; ++p) search.edges.push_back(actual(a[p], block.shift));
            }
        };
        auto full = [&](int b) { search.parts.push_back(full_slice(b, len(b))); };
        slices(l, r, part, full);
    }

    static ll select_small(std::array<ll, small_query>& values, int size, int k) {
        std::nth_element(values.begin(), values.begin() + k - 1, values.begin() + size);
        return values[k - 1];
    }

    static ll select(Selection& search, int k, ll size) {
        auto& edges = search.edges;
        auto& parts = search.parts;
        if (parts.empty()) {
            std::nth_element(edges.begin(), edges.begin() + k - 1, edges.end());
            return edges[k - 1];
        }
        ll low = LLONG_MAX, high = LLONG_MIN;
        for (const auto& part : parts) {
            low = std::min(low, part.value(part.first));
            high = std::max(high, part.value(part.last - 1));
        }
        if (!edges.empty()) {
            auto [edge_low, edge_high] = std::minmax_element(edges.begin(), edges.end());
            low = std::min(low, *edge_low);
            high = std::max(high, *edge_high);
        }
        if (k == 1) return low;
        if (k == size) return high;
        if (ull(high) - ull(low) < 256) {
            size_t keys = edges.size();
            for (const auto& part : parts) keys += part.last - part.first;
            if (keys <= 64 + 8 * parts.size()) {
                std::array<ll, 256> freq{};
                for (ll x : edges) ++freq[ull(x) - ull(low)];
                for (const auto& part : parts) {
                    ll count = part.before(part.first);
                    for (size_t i = part.first; i < part.last; ++i) {
                        ll next = part.before(i + 1);
                        freq[ull(part.value(i)) - ull(low)] += next - count;
                        count = next;
                    }
                }
                size_t j = 0;
                while (k > freq[j]) k -= int(freq[j++]);
                return low + ll(j);
            }
        }

        auto edge_first = edges.begin(), edge_last = edges.end();
        size_t partition_budget = 4 * edges.size();
        while (low < high) {
            if (edge_first == edge_last && parts.size() == 1) return parts.front().kth(k);
            if (parts.empty()) {
                auto at = edge_first + k - 1;
                std::nth_element(edge_first, at, edge_last);
                return *at;
            }
            if (size_t(edge_last - edge_first) > partition_budget) {
                // A lopsided split can retain many edge values. Sort after a linear budget.
                std::sort(edge_first, edge_last);
                parts.push_back({&*edge_first, nullptr, 0, size_t(edge_last - edge_first)});
                edge_first = edge_last;
            }
            ll pivot = midpoint(low, high);
            ll floor = LLONG_MIN, ceil = LLONG_MAX;
            partition_budget -= size_t(edge_last - edge_first);
            auto edge_cut = std::partition(edge_first, edge_last, [&](ll value) {
                if (value <= pivot) {
                    floor = std::max(floor, value);
                    return true;
                }
                ceil = std::min(ceil, value);
                return false;
            });
            ll count = edge_cut - edge_first;
            for (auto& part : parts) {
                part.cut = part.split(pivot);
                count += part.before(part.cut) - part.before(part.first);
            }

            // Bound the next round by actual keys so large gaps cost one round.
            size_t used = 0;
            if (count >= k) {
                high = floor;
                edge_last = edge_cut;
                for (auto& part : parts) {
                    if (part.first == part.cut) continue;
                    part.last = part.cut;
                    high = std::max(high, part.value(part.last - 1));
                    parts[used++] = part;
                }
            } else {
                low = ceil;
                edge_first = edge_cut;
                k -= static_cast<int>(count);
                for (auto& part : parts) {
                    if (part.cut == part.last) continue;
                    part.first = part.cut;
                    low = std::min(low, part.value(part.first));
                    parts[used++] = part;
                }
            }
            parts.resize(used);
        }
        return low;
    }

};

}  // namespace nq

#endif
