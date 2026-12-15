#pragma once

#include <unordered_map>
#include "inversion_count.hpp"
#include "static_inversion_mo.cpp"
#include "static_order.cpp"
#include "tree_path.hpp"

template<class Backend, bool OnEdges = false>
struct NqTreeInversion {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;

    NqTreeInversion() = default;
    NqTreeInversion(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        data.init(path.build(values, edges, root));
    }

    void set(int u, ll value) { data.set(path.item_index(u), value); }
    void add(int u, ll delta) { data.add(path.item_index(u), delta); }
    void set(int u, int v, ll value) { nq::path_set(data, path.segments(u, v), value); }
    void add(int u, int v, ll delta) { nq::path_add(data, path.segments(u, v), delta); }

    ll inversion_count(int u, int v) const {
        auto parts = path.segments(u, v);
        return parts.count ? count_parts(data, parts, 0) : 0;
    }

private:
    Path path;
    Backend data;
    mutable nq::InversionWorkspace<ll> work;

    template<class B>
    static auto count_parts(const B& backend, const NqTreePath::Segments& parts, int)
        -> decltype(backend.inversion_count(parts)) {
        return backend.inversion_count(parts);
    }

    template<class B>
    ll count_parts(const B& backend, const NqTreePath::Segments& parts, long) const {
        if (parts.count == 1) {
            auto part = parts.data[0];
            return backend.inversion_count(part.l, part.r, part.reverse);
        }
        work.values.clear();
        work.values.reserve(parts.length());
        for (auto part : parts) {
            size_t start = work.values.size();
            backend.for_each_value(part.l, part.r, [&](ll x) { work.values.push_back(x); });
            if (part.reverse) std::reverse(work.values.begin() + start, work.values.end());
        }
        return work.solve();
    }
};

template<bool OnEdges>
struct NqTreeStaticInversion {
    using ll = long long;
    using Path = NqTreeValuePath<OnEdges, false>;
    using Input = typename Path::Input;
    using Edges = typename Path::Edges;
    NqTreeStaticInversion() = default;
    NqTreeStaticInversion(Input values, const Edges& edges, int root = 1) {
        init(values, edges, root);
    }
    void init(Input values, const Edges& edges, int root = 1) {
        a = path.build(values, edges, root);
        queries.clear();
    }

    int add_query(int u, int v) {
        int id = nq::index_size(queries.size());
        queries.emplace_back(u, v);
        return id;
    }

    std::vector<ll> solve_inversions() const {
        std::vector<ll> result(queries.size());
        nq::InversionWorkspace<ll> work;
        ll total = 0;
        for (auto [u, v] : queries) total += path.length(u, v);
        if (total <= 4 * (ll(path.size()) + ll(queries.size()))) {
            for (size_t i = 0; i < queries.size(); ++i) {
                auto [u, v] = queries[i];
                result[i] = solve_path(path.segments(u, v), work);
            }
            return result;
        }

        std::vector<std::pair<int, int>> ranges;
        std::vector<int> ids;
        std::vector<size_t> stops;
        stops.reserve(queries.size() + 1);
        stops.push_back(0);
        bool has_cross = false;
        {
            std::unordered_map<ll, int, nq::Hash64> index;
            for (size_t q = 0; q < queries.size(); ++q) {
                auto [u, v] = queries[q];
                auto parts = path.segments(u, v);
                if (parts.count > 1 && parts.length() <= 32) {
                    result[q] = solve_path(parts, work);
                    stops.push_back(ids.size());
                    continue;
                }
                has_cross |= parts.count > 1;
                for (auto part : parts) {
                    ll key = (ll(part.l) << 32) | part.r;
                    auto [it, inserted] = index.try_emplace(key, nq::index_size(ranges.size()));
                    if (inserted) ranges.emplace_back(part.l, part.r);
                    ids.push_back(part.reverse ? -it->second - 1 : it->second);
                }
                stops.push_back(ids.size());
            }
        }

        if (ranges.empty()) return result;
        std::vector<StaticInversionMo::Counts> within;
        CrossOrder cross;
        {
            StaticInversionMo mo(a);
            for (auto [l, r] : ranges) mo.add_query(l, r);
            within = mo.solve_counts();
            if (has_cross) cross.init(mo.symbols(), mo.alphabet_size());
        }
        std::unordered_map<ll, ll, nq::Hash64> cross_cache;
        size_t cache_limit = std::min<size_t>(a.size(), 65536);
        auto cross_inversions = [&](int first, int second, ll& budget) {
            auto [l1, r1] = ranges[first];
            auto [l2, r2] = ranges[second];
            Slice a{l1, r1 + 1}, b{l2, r2 + 1};
            auto count_pair_inversions = [&] {
                return cross.dense_prefix.empty() ? count_pair(cross, 0, a, b, budget)
                                                  : count_dense_pair(cross, 0, a, b);
            };
            if (r1 - l1 < 63 || r2 - l2 < 63) return count_pair_inversions();
            ll key = (ll(first) << 32) | second;
            auto it = cross_cache.find(key);
            if (it != cross_cache.end()) return it->second;
            ll count = count_pair_inversions();
            if (count >= 0 && cross_cache.size() < cache_limit) cross_cache.emplace(key, count);
            return count;
        };
        for (size_t q = 0; q < queries.size(); ++q) {
            int size = int(stops[q + 1] - stops[q]);
            if (!size) continue;
            ll answer = 0;
            int length = 0, used = 0;
            std::array<Slice, NqTreePath::Segments::capacity> slices;
            for (size_t i = stops[q]; i < stops[q + 1]; ++i) {
                int id = decode(ids[i]);
                auto [l, r] = ranges[id];
                auto count = within[id];
                if (ids[i] < 0) {
                    answer += ll(r - l + 1) * (r - l) / 2 - count.equal_pairs - count.inversions;
                } else {
                    answer += count.inversions;
                }
                slices[used++] = {l, r + 1};
                length += r - l + 1;
            }
            ll budget = ll(length) * (1 + (31 - __builtin_clz(unsigned(length))));
            ll between = 0;
            if (!cross.dense_prefix.empty()) {
                for (size_t i = stops[q]; i < stops[q + 1]; ++i) {
                    for (size_t j = i + 1; j < stops[q + 1]; ++j) {
                        between += cross_inversions(decode(ids[i]), decode(ids[j]), budget);
                    }
                }
            } else if (size == 2) {
                between = cross_inversions(decode(ids[stops[q]]), decode(ids[stops[q] + 1]), budget);
            } else if (size > 2) {
                between = count_cross(cross, 0, slices.data(), size, budget);
            }
            if (between >= 0) result[q] = answer + between;
            else {
                auto [u, v] = queries[q];
                result[q] = solve_path(path.segments(u, v), work);
            }
        }
        return result;
    }

private:
    Path path;
    std::vector<ll> a;
    std::vector<std::pair<int, int>> queries;

    static int decode(int id) { return id >= 0 ? id : -(id + 1); }

    struct Slice { int l, r; };

    struct CrossOrder : StaticRangeOrder::WaveletMatrix {
        using Matrix = StaticRangeOrder::WaveletMatrix;
        size_t width = 0;
        std::vector<int> dense_prefix;

        void init(const std::vector<int>& symbols, int kinds) {
            Matrix::init(symbols, kinds);
            width = symbols.size() + 1;
            // Keep direct rank lookups when the whole table fits in cache.
            if (width * K > (1u << 18)) return;
            dense_prefix.resize(width * K);
            for (int d = 0; d < K; ++d) {
                int* row = dense_prefix.data() + size_t(d) * width;
                for (size_t i = 0; i < width; ++i) row[i] = Matrix::rank(d, int(i), int(i)).first;
            }
            std::vector<int>().swap(prefix);
            std::vector<uint64_t>().swap(bits);
        }

        std::pair<int, int> rank(int d, int l, int r) const {
            if (dense_prefix.empty()) return Matrix::rank(d, l, r);
            const int* row = dense_prefix.data() + size_t(d) * width;
            return {row[l], row[r]};
        }
    };

    static ll count_dense_pair(const CrossOrder& wavelet, int level, Slice a, Slice b) {
        if (a.l == a.r || b.l == b.r || level == wavelet.K) return 0;
        const int* row = wavelet.dense_prefix.data() + size_t(level) * wavelet.width;
        int a_lo = row[a.l], a_hi = row[a.r], b_lo = row[b.l], b_hi = row[b.r];
        int z = wavelet.z[level];
        ll answer = ll(a_hi - a_lo) * (b.r - b.l - (b_hi - b_lo));
        answer += count_dense_pair(wavelet, level + 1, {a.l - a_lo, a.r - a_hi}, {b.l - b_lo, b.r - b_hi});
        answer += count_dense_pair(wavelet, level + 1, {z + a_lo, z + a_hi}, {z + b_lo, z + b_hi});
        return answer;
    }

    static ll count_pair(const CrossOrder& wavelet, int level,
                         Slice a, Slice b, ll& budget) {
        if (a.l == a.r || b.l == b.r || level == wavelet.K) return 0;
        if ((budget -= 2) < 0) return -1;
        auto [a_lo, a_hi] = wavelet.rank(level, a.l, a.r);
        auto [b_lo, b_hi] = wavelet.rank(level, b.l, b.r);
        ll left = count_pair(wavelet, level + 1, {a.l - a_lo, a.r - a_hi}, {b.l - b_lo, b.r - b_hi}, budget);
        if (left < 0) return -1;
        int z = wavelet.z[level];
        ll right = count_pair(wavelet, level + 1, {z + a_lo, z + a_hi}, {z + b_lo, z + b_hi}, budget);
        if (right < 0) return -1;
        return left + right + ll(a_hi - a_lo) * (b.r - b.l - (b_hi - b_lo));
    }

    // A slice's orientation only affects pairs inside that slice. On each
    // value-prefix branch, earlier slices' ones beat later slices' zeros.
    static ll count_cross(const CrossOrder& wavelet, int level,
                          const Slice* slices, int size, ll& budget) {
        if (size == 2) return count_pair(wavelet, level, slices[0], slices[1], budget);
        if (level == wavelet.K) return 0;
        if ((budget -= size) < 0) return -1;
        std::array<Slice, NqTreePath::Segments::capacity> left, right;
        int nl = 0, nr = 0, ones = 0;
        ll answer = 0;
        for (int i = 0; i < size; ++i) {
            auto [l, r] = slices[i];
            auto [lo, hi] = wavelet.rank(level, l, r);
            int zero_count = r - l - (hi - lo);
            answer += ll(ones) * zero_count;
            ones += hi - lo;
            if (zero_count) left[nl++] = {l - lo, r - hi};
            if (hi > lo) right[nr++] = {wavelet.z[level] + lo, wavelet.z[level] + hi};
        }
        if (nl > 1) {
            ll value = count_cross(wavelet, level + 1, left.data(), nl, budget);
            if (value < 0) return value;
            answer += value;
        }
        if (nr > 1) {
            ll value = count_cross(wavelet, level + 1, right.data(), nr, budget);
            if (value < 0) return value;
            answer += value;
        }
        return answer;
    }

    ll solve_path(const NqTreePath::Segments& parts, nq::InversionWorkspace<ll>& work) const {
        if (!parts.count) return 0;
        if (parts.count == 1) {
            auto part = parts.data[0];
            return work.solve_range(a.data() + part.l, a.data() + part.r + 1, part.reverse);
        }
        work.values.clear();
        work.values.reserve(parts.length());
        for (auto part : parts) {
            if (!part.reverse) work.values.insert(work.values.end(), a.begin() + part.l, a.begin() + part.r + 1);
            else for (int p = part.r; p >= part.l; --p) work.values.push_back(a[p]);
        }
        return work.solve();
    }
};

using TreeStaticInversion = NqTreeStaticInversion<false>;
