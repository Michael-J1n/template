#ifndef NQ_STATIC_MO_FRQ_CPP
#define NQ_STATIC_MO_FRQ_CPP

#include <unordered_map>
#include "mo_support.hpp"
#include "static_block_index.hpp"

struct StaticMoFrq {
    using ll = long long;
    using Hash = nq::Hash64;
    using Table = std::unordered_map<ll, int, Hash>;

    StaticMoFrq() = default;
    StaticMoFrq(const std::vector<ll>& nums) { init(nums); }
    void init(const std::vector<ll>& nums) {
        int n = nq::index_size(nums.size());
        vals.clear();
        ranks.resize(n);
        std::unordered_map<ll, int, Hash> symbols;
        symbols.reserve(std::min(n, 65536));
        for (int i = 0; i < n; ++i) {
            auto [it, inserted] = symbols.try_emplace(nums[i], int(vals.size()));
            if (inserted) vals.push_back(nums[i]);
            ranks[i] = it->second;
        }
        queries.clear();
    }
    int add_query(int l, int r) { return nq::add_mo_query(queries, int(ranks.size()), l, r); }

    std::vector<int> solve_distinct() const {
        std::vector<int> result(queries.size()), count(vals.size());
        int different = 0;
        run([&](int id, int delta) {
            bool was_present = count[id] != 0;
            count[id] += delta;
            different += int(count[id] != 0) - int(was_present);
        }, [&](int id) { result[id] = different; });
        return result;
    }

    std::vector<Table> solve_tables() const {
        std::vector<Table> result(queries.size());
        int n = int(ranks.size()), last = -1;
        ll total = 0;
        for (const auto& q : queries) if (q.l <= q.r) {
            last = std::max(last, q.r);
            total += q.r - q.l + 1;
        }
        if (last < 0) return result;
        if (vals.size() == 1) {
            for (const auto& q : queries) if (q.l <= q.r) result[q.id].emplace(vals[0], q.r - q.l + 1);
            return result;
        }
        if (vals.size() == ranks.size() || total <= last + 1) {
            for (const auto& q : queries) if (q.l <= q.r) {
                auto& table = result[q.id];
                table.reserve(std::min(size_t(q.r - q.l + 1), vals.size()));
                for (int p = q.l; p <= q.r; ++p) ++table[vals[ranks[p]]];
            }
            return result;
        }

        std::vector<int> previous(last + 1), before(last + 1), count(vals.size());
        {
            std::vector<int> last_position(vals.size(), -1);
            for (int p = 0; p <= last; ++p) {
                int id = ranks[p];
                previous[p] = last_position[id];
                last_position[id] = p;
                before[p] = count[id]++;
            }
        }
        PreviousMinimum minimum(previous);
        std::fill(count.begin(), count.end(), 0);
        std::vector<int> head(last + 1, -1), next(queries.size());
        for (const auto& q : queries) if (q.l <= q.r) {
            next[q.id] = head[q.r];
            head[q.r] = q.id;
        }

        int repeats = n - int(vals.size());
        std::vector<int> first_positions;
        for (int r = 0; r <= last; ++r) {
            ++count[ranks[r]];
            for (int id = head[r]; id != -1; id = next[id]) {
                int l = queries[id].l, len = r - l + 1;
                auto& table = result[id];
                auto emit = [&](int p) {
                    int x = ranks[p];
                    table.emplace(vals[x], count[x] - before[p]);
                };
                if (len <= 32 || len / 2 >= repeats) {
                    // In the second case, at least half the positions are first occurrences.
                    table.reserve(std::min(size_t(len), vals.size()));
                    for (int p = l; p <= r; ++p) if (previous[p] < l) emit(p);
                } else {
                    first_positions.clear();
                    auto collect = [&](int p) { first_positions.push_back(p); };
                    minimum.report(l, r, l, collect);
                    table.reserve(first_positions.size());
                    for (int p : first_positions) emit(p);
                }
            }
        }
        return result;
    }

    std::vector<ll> solve_mode() const {
        std::vector<ll> result(queries.size());
        if (queries.empty()) return result;
        auto order = nq::unique_values(vals);
        std::vector<int> sorted_id(vals.size());
        for (size_t i = 0; i < vals.size(); ++i) sorted_id[i] = nq::value_rank(order, vals[i]);
        nq::ModeCounter mode(int(vals.size()));
        run([&](int id, int delta) { mode.adjust(sorted_id[id], delta); },
            [&](int id) { result[id] = order[mode.mode()]; });
        return result;
    }

private:
    struct PreviousMinimum {
        const std::vector<int>& previous;
        nq::StaticExtremeIndex<false> index;

        explicit PreviousMinimum(const std::vector<int>& positions) : previous(positions) {
            index.init(int(previous.size()), [&](int p) { return previous[p]; });
        }

        template<class Emit>
        void report(int l, int r, int threshold, Emit& emit) const {
            auto key = [&](int p) { return previous[p]; };
            while (l <= r) {
                int p = index.index(l, r, key);
                if (previous[p] >= threshold) return;
                emit(p);
                if (p - l < r - p) {
                    report(l, p - 1, threshold, emit);
                    l = p + 1;
                } else {
                    report(p + 1, r, threshold, emit);
                    r = p - 1;
                }
            }
        }
    };

    std::vector<ll> vals;
    std::vector<int> ranks;
    std::vector<nq::MoQuery> queries;

    template<class Adjust, class Answer>
    void run(Adjust adjust, Answer answer) const {
        auto move = [&](int p, int delta) { adjust(ranks[p], delta); };
        nq::run_mo(int(ranks.size()), queries, 0, move, move, [](int, int, int) {},
                   [&](const nq::MoQuery& q) { answer(q.id); });
    }
};

#endif
