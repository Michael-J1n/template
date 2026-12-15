#ifndef NQ_STATIC_INVERSION_MO_CPP
#define NQ_STATIC_INVERSION_MO_CPP

#include <array>
#include "count_fenwick.hpp"
#include "mo_support.hpp"

// Batch inversions of static closed intervals. Sparse workloads walk a
// Fenwick-backed Mo window; dense workloads group endpoint contributions
// by prefix length and evaluate each with two array accesses.
struct StaticInversionMo {
    using ll = long long;
    struct Counts { ll inversions = 0, equal_pairs = 0; };

    StaticInversionMo() = default;
    StaticInversionMo(const std::vector<ll>& nums) { init(nums); }
    void init(const std::vector<ll>& nums) {
        int n = nq::index_size(nums.size());
        auto values = nq::unique_values(nums);
        kinds = int(values.size());
        ranks.resize(n);
        for (int i = 0; i < n; ++i) ranks[i] = nq::value_rank(values, nums[i]);
        queries.clear();
    }
    int add_query(int l, int r) { return nq::add_mo_query(queries, int(ranks.size()), l, r); }
    int alphabet_size() const { return kinds; }
    const std::vector<int>& symbols() const { return ranks; }

    std::vector<ll> solve_inversions() const {
        std::vector<ll> result(queries.size());
        solve<false>([&](int id, Counts count) { result[id] = count.inversions; });
        return result;
    }

    std::vector<Counts> solve_counts() const {
        std::vector<Counts> result(queries.size());
        solve<true>([&](int id, Counts count) { result[id] = count; });
        return result;
    }

private:
    using ull = nq::ull;
    int kinds = 0;
    std::vector<int> ranks;
    std::vector<nq::MoQuery> queries;

    struct Event { int l, end, next; uint32_t target; };

    template<bool Equal, class Answer>
    void solve(Answer answer) const {
        if (queries.empty()) return;
        if (kinds <= 1) {
            if constexpr (Equal) {
                for (const auto& q : queries) if (q.l <= q.r) {
                    ll len = ll(q.r) - q.l + 1;
                    answer(q.id, {0, len * (len - 1) / 2});
                }
            }
            return;
        }
        if constexpr (!Equal) if (std::is_sorted(ranks.begin(), ranks.end())) return;
        if (kinds <= 4) return low_alphabet<Equal>(answer);

        int n = int(ranks.size());
        auto order = nq::mo_order(n, queries, 0);
        if (order.empty()) return;
        int bits = 32 - __builtin_clz(unsigned(kinds));
        int shift = bits / 2;
        int left = queries[order.front()].l, right = left - 1;
        ll moves = 0;
        for (int i : order) {
            const auto& q = queries[i];
            if (nq::separated(left, right, q)) {
                moves += ll(right - left + 1) + (q.r - q.l + 1);
            } else {
                moves += ll(std::abs(q.l - left)) + std::abs(q.r - right);
            }
            left = q.l;
            right = q.r;
        }
        // Batch only when saving logarithmic work at moved positions pays for
        // the dense prefix sweep. Keep the packed event ID within 32 bits.
        int amortization = std::max(12, (3 << shift) / (2 * bits));
        if (kinds >= 16 && moves > ll(n) * amortization &&
            order.size() <= size_t(std::numeric_limits<int>::max() / 2)) {
            grouped<Equal>(order, shift, answer);
        } else {
            fenwick<Equal>(order, answer);
        }
    }

    template<bool Equal, class Answer>
    void low_alphabet(Answer answer) const {
        int last = -1;
        for (const auto& q : queries) if (q.l <= q.r) last = std::max(last, q.r);
        if (last < 0) return;
        std::vector<std::array<int, 3>> prefix(size_t(last) + 2);
        std::vector<ll> inversions(prefix.size());
        for (int p = 0; p <= last; ++p) {
            int id = ranks[p];
            auto& next = prefix[p + 1];
            next = prefix[p];
            int larger = 0;
            for (int x = id + 1; x < kinds; ++x) larger += next[x - 1];
            if (id) ++next[id - 1];
            inversions[p + 1] = inversions[p] + larger;
        }
        for (const auto& q : queries) if (q.l <= q.r) {
            int l = q.l, end = q.r + 1;
            Counts count{inversions[end] - inversions[l], 0};
            int earlier = 0, remaining = end - l;
            for (int x = kinds - 1; x > 0; --x) {
                int same = prefix[end][x - 1] - prefix[l][x - 1];
                count.inversions -= ll(earlier) * same;
                if constexpr (Equal) count.equal_pairs += ll(same) * (same - 1) / 2;
                earlier += prefix[l][x - 1];
                remaining -= same;
            }
            count.inversions -= ll(earlier) * remaining;
            if constexpr (Equal) count.equal_pairs += ll(remaining) * (remaining - 1) / 2;
            answer(q.id, count);
        }
    }

    template<bool Equal, class Answer>
    void fenwick(const std::vector<int>& order, Answer answer) const {
        nq::CountFenwick bit(kinds);
        std::vector<int> frequency(Equal ? kinds : 0);
        Counts count;
        int len = 0;
        auto move = [&](int p, int delta, bool left) {
            int id = ranks[p];
            if (delta < 0) {
                bit.add(id, -1);
                --len;
                if constexpr (Equal) count.equal_pairs -= --frequency[id];
            }
            int pairs = left ? bit.prefix(id) : len - bit.prefix(id + 1);
            count.inversions += ll(delta) * pairs;
            if (delta > 0) {
                bit.add(id, 1);
                ++len;
                if constexpr (Equal) count.equal_pairs += frequency[id]++;
            }
        };
        nq::walk_mo(order, queries, [&](int p, int d) { move(p, d, true); },
                    [&](int p, int d) { move(p, d, false); }, [](int, int, int) {},
                    [&](const nq::MoQuery& q) { answer(q.id, count); });
    }

    template<bool Equal, class Answer>
    void grouped(const std::vector<int>& order, int shift, Answer answer) const {
        int n = int(ranks.size());
        std::vector<int> heads(size_t(n) + 1, -1);
        std::vector<Event> events;
        events.reserve(order.size() * 2);
        std::vector<ull> inv(order.size()), eq(Equal ? order.size() : 0);
        std::vector<int> frequency(kinds);
        int last_prefix = 0;

        {
            nq::CountFenwick bit(kinds);
            std::vector<ll> less(size_t(n) + 1), greater(size_t(n) + 1);
            std::vector<ll> equal(Equal ? size_t(n) + 1 : 0);
            for (int p = 0; p < n; ++p) {
                int id = ranks[p];
                int smaller = bit.prefix(id), same = frequency[id]++;
                less[p + 1] = less[p] + smaller;
                greater[p + 1] = greater[p] + (p - smaller - same);
                if constexpr (Equal) equal[p + 1] = equal[p] + same;
                bit.add(id, 1);
            }
            int l = queries[order.front()].l, r = l - 1;
            for (uint32_t i = 0; i < order.size(); ++i) {
                const auto& q = queries[order[i]];
                // Adding a right endpoint uses greater-before-p minus
                // greater-before-l. Adding a left endpoint uses less-through-r
                // minus less-before-p. Equal pairs also exclude the new item.
                auto schedule = [&](int start, int end, int prefix, bool from_right, bool added) {
                    const auto& base = from_right ? greater : less;
                    bool plus_base = from_right == added;
                    ll base_pairs = base[end] - base[start];
                    inv[i] += ull(plus_base ? base_pairs : -base_pairs);
                    if constexpr (Equal) {
                        ll base_equal = equal[end] - equal[start] + (from_right ? 0 : end - start);
                        eq[i] += ull(plus_base ? base_equal : -base_equal);
                    }
                    if (!prefix) return;
                    // High bits identify the transition; low bits select the rank
                    // count and whether its correction is added or subtracted.
                    uint32_t target = 4 * i + unsigned(from_right) + 2 * unsigned(!plus_base);
                    int next = heads[prefix];
                    heads[prefix] = int(events.size());
                    events.push_back({start, end, next, target});
                    last_prefix = std::max(last_prefix, prefix);
                };

                if (nq::separated(l, r, q)) {
                    schedule(l, r + 1, l, true, false);
                    l = q.l;
                    r = l - 1;
                }
                if (q.l < l) {
                    schedule(q.l, l, r + 1, false, true);
                    l = q.l;
                }
                if (q.r > r) {
                    schedule(r + 1, q.r + 1, l, true, true);
                    r = q.r;
                }
                if (q.l > l) {
                    schedule(l, q.l, r + 1, false, false);
                    l = q.l;
                }
                if (q.r < r) {
                    schedule(q.r + 1, r + 1, l, true, false);
                    r = q.r;
                }
            }
        }

        if constexpr (Equal) std::fill(frequency.begin(), frequency.end(), 0);
        std::vector<int> within(size_t(kinds) + 1);
        std::vector<int> before((kinds >> shift) + 1);

        for (int prefix = 1; prefix <= last_prefix; ++prefix) {
            int value = ranks[prefix - 1], block = value >> shift;
            if constexpr (Equal) ++frequency[value];
            size_t end = std::min(within.size(), size_t(block + 1) << shift);
            for (size_t p = size_t(value) + 1; p < end; ++p) ++within[p];
            for (int b = block + 1; b < int(before.size()); ++b) ++before[b];

            for (int e = heads[prefix]; e != -1; e = events[e].next) {
                auto event = events[e];
                ll pairs = 0, same = 0;
                bool greater = event.target & 1;
                if (greater) {
                    for (int p = event.l; p < event.end; ++p) {
                        int id = ranks[p];
                        pairs += prefix - within[id + 1] - before[(id + 1) >> shift];
                        if constexpr (Equal) same += frequency[id];
                    }
                } else {
                    for (int p = event.l; p < event.end; ++p) {
                        int id = ranks[p];
                        pairs += within[id] + before[id >> shift];
                        if constexpr (Equal) same += frequency[id];
                    }
                }
                size_t i = event.target >> 2;
                bool add = event.target & 2;
                inv[i] += ull(add ? pairs : -pairs);
                if constexpr (Equal) eq[i] += ull(add ? same : -same);
            }
        }

        ull inversions = 0, equal_pairs = 0;
        for (size_t i = 0; i < order.size(); ++i) {
            inversions += inv[i];
            if constexpr (Equal) equal_pairs += eq[i];
            answer(queries[order[i]].id, {nq::from_bits(inversions), nq::from_bits(equal_pairs)});
        }
    }
};

#endif
