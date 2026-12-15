#pragma once

#include <utility>
#include <vector>
#include "numeric.hpp"

namespace nq {

// Scalar frequency queries reuse the probe table without allocating a node per key.
class FrequencyCounter {
    struct Slot {
        ll key;
        int count;
        uint32_t epoch = 0;
    };

    std::vector<Slot> table;
    uint32_t epoch = 1;
    int keys = 0;

    Slot& slot(ll key) {
        size_t mask = table.size() - 1;
        size_t i = Hash64{}(key) & mask;
        while (table[i].epoch == epoch && table[i].key != key) i = (i + 1) & mask;
        return table[i];
    }

    void grow() {
        auto old = std::move(table);
        table.resize(old.size() * 2);
        for (auto& value : old) if (value.epoch == epoch) slot(value.key) = value;
    }

public:
    void clear() {
        keys = 0;
        if (++epoch == 0) {
            for (auto& value : table) value.epoch = 0;
            ++epoch;
        }
    }

    int size() const { return keys; }

    int add(ll key, int count = 1) {
        if (table.empty()) table.resize(16);
        auto& value = slot(key);
        if (value.epoch == epoch) return value.count += count;
        if (size_t(keys) * 2 == table.size()) {
            grow();
            slot(key) = {key, count, epoch};
        } else {
            value = {key, count, epoch};
        }
        ++keys;
        return count;
    }
};

}  // namespace nq
