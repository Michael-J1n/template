#pragma once

#include <utility>
#include <vector>
#include "numeric.hpp"

namespace nq {

// Merge ordered histograms. Only pairs taken from different runs are counted here.
class InversionRuns {
    struct Key {
        ll value;
        int count;
    };
    struct Run {
        size_t end;
        int count;
    };
    std::vector<Key> keys, scratch;
    std::vector<Run> runs;

    static void append(std::vector<Key>& a, size_t start, Key key) {
        if (a.size() > start && a.back().value == key.value) a.back().count += key.count;
        else a.push_back(key);
    }

public:
    void clear() {
        keys.clear();
        runs.clear();
    }

    void add(ll value, int count) {
        append(keys, runs.empty() ? 0 : runs.back().end, {value, count});
    }

    void end_run(int count) { runs.push_back({keys.size(), count}); }

    ll solve() {
        ll answer = 0;
        scratch.reserve(keys.size());
        while (runs.size() > 1) {
            scratch.clear();
            size_t first = 0, used = 0;
            for (size_t i = 0; i < runs.size(); i += 2) {
                size_t split = runs[i].end;
                if (i + 1 == runs.size()) {
                    scratch.insert(scratch.end(), keys.begin() + first, keys.begin() + split);
                    runs[used++] = {scratch.size(), runs[i].count};
                    break;
                }

                size_t last = runs[i + 1].end, start = scratch.size();
                int left = runs[i].count;
                size_t p = first, q = split;
                while (p < split && q < last) {
                    if (keys[p].value <= keys[q].value) {
                        left -= keys[p].count;
                        append(scratch, start, keys[p++]);
                    } else {
                        answer += ll(left) * keys[q].count;
                        append(scratch, start, keys[q++]);
                    }
                }
                while (p < split) append(scratch, start, keys[p++]);
                while (q < last) append(scratch, start, keys[q++]);
                runs[used++] = {scratch.size(), runs[i].count + runs[i + 1].count};
                first = last;
            }
            runs.resize(used);
            keys.swap(scratch);
        }
        return answer;
    }
};

}  // namespace nq
