#ifndef LIBRARY_SORT_H
#define LIBRARY_SORT_H

#include <vector>
#include <algorithm>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <cmath>
#include <cstddef>
#include <type_traits>

namespace detail {

template <typename RandomIt, typename Compare>
void insertionSortRange(RandomIt first, RandomIt last, Compare comp) {
    if (first == last) return;
    for (auto it = std::next(first); it != last; ++it) {
        auto key = std::move(*it);
        auto pos = it;
        while (pos != first && comp(key, *std::prev(pos))) {
            *pos = std::move(*std::prev(pos));
            --pos;
        }
        *pos = std::move(key);
    }
}

template <typename T>
void rebalanceLibraryArray(std::vector<T>& slots,
                           std::vector<bool>& occupied,
                           std::size_t active_count,
                           std::size_t gap_factor) {
    if (active_count == 0) return;

    std::vector<T> compact;
    compact.reserve(active_count);
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (occupied[i]) {
            compact.push_back(std::move(slots[i]));
        }
    }

    std::size_t step = gap_factor + 1;
    std::size_t new_size = active_count * step + 1;
    std::vector<T> new_slots(new_size);
    std::vector<bool> new_occupied(new_size, false);

    for (std::size_t i = 0; i < compact.size(); ++i) {
        std::size_t idx = std::min(i * step + gap_factor / 2, new_size - 1);
        while (idx < new_size && new_occupied[idx]) {
            ++idx;
        }
        if (idx >= new_size) {
            idx = new_size - 1;
            while (idx > 0 && new_occupied[idx]) {
                --idx;
            }
        }
        new_slots[idx] = std::move(compact[i]);
        new_occupied[idx] = true;
    }

    slots.swap(new_slots);
    occupied.swap(new_occupied);
}

template <typename T, typename Compare>
std::size_t binarySearchGapped(const std::vector<T>& slots,
                               const std::vector<bool>& occupied,
                               const T& value,
                               Compare comp) {
    std::vector<std::size_t> active_indices;
    active_indices.reserve(slots.size());
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (occupied[i]) {
            active_indices.push_back(i);
        }
    }

    if (active_indices.empty()) return 0;

    std::size_t lo = 0;
    std::size_t hi = active_indices.size();
    while (lo < hi) {
        std::size_t mid = lo + (hi - lo) / 2;
        if (comp(slots[active_indices[mid]], value)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    if (lo < active_indices.size()) {
        return active_indices[lo];
    }
    return std::min(active_indices.back() + 1, slots.size() - 1);
}

template <typename T>
void insertIntoGapped(std::vector<T>& slots,
                      std::vector<bool>& occupied,
                      std::size_t target_pos,
                      T value) {
    if (target_pos >= slots.size()) {
        target_pos = slots.size() - 1;
    }

    if (!occupied[target_pos]) {
        slots[target_pos] = std::move(value);
        occupied[target_pos] = true;
        return;
    }

    std::size_t right = target_pos + 1;
    while (right < slots.size() && occupied[right]) {
        ++right;
    }

    if (right < slots.size()) {
        for (std::size_t i = right; i > target_pos; --i) {
            slots[i] = std::move(slots[i - 1]);
            occupied[i] = occupied[i - 1];
        }
        slots[target_pos] = std::move(value);
        occupied[target_pos] = true;
        return;
    }

    std::size_t left = target_pos;
    while (left > 0 && occupied[left - 1]) {
        --left;
    }
    if (left > 0) {
        --left;
        for (std::size_t i = left; i < target_pos; ++i) {
            slots[i] = std::move(slots[i + 1]);
            occupied[i] = occupied[i + 1];
        }
        slots[target_pos] = std::move(value);
        occupied[target_pos] = true;
    }
}

template <typename RandomIt, typename Compare>
void librarySortRange(RandomIt first, RandomIt last, Compare comp) {
    using ValueType = typename std::iterator_traits<RandomIt>::value_type;
    std::size_t n = static_cast<std::size_t>(std::distance(first, last));
    if (n <= 1) return;

    const std::size_t gap_factor = 1;
    std::vector<ValueType> slots(n * (gap_factor + 1) + 1);
    std::vector<bool> occupied(slots.size(), false);

    std::size_t active_count = 0;
    std::size_t next_rebalance = 2;

    for (auto it = first; it != last; ++it) {
        if (active_count == 0) {
            std::size_t mid = slots.size() / 2;
            slots[mid] = *it;
            occupied[mid] = true;
            active_count = 1;
            continue;
        }

        std::size_t free_slots = 0;
        for (bool occ : occupied) {
            if (!occ) ++free_slots;
        }
        if (free_slots <= 1 || active_count >= next_rebalance) {
            rebalanceLibraryArray(slots, occupied, active_count, gap_factor);
            next_rebalance = std::max<std::size_t>(next_rebalance * 2, active_count + 1);
        }

        std::size_t pos = binarySearchGapped(slots, occupied, *it, comp);
        insertIntoGapped(slots, occupied, pos, *it);
        ++active_count;
    }

    auto out = first;
    for (std::size_t i = 0; i < slots.size() && out != last; ++i) {
        if (occupied[i]) {
            *out = std::move(slots[i]);
            ++out;
        }
    }
}

template <typename T, typename Compare>
std::size_t computeBucketIndex(const T& val,
                               const T& min_val,
                               const T& max_val,
                               std::size_t bucket_count,
                               Compare comp) {
    if (!comp(min_val, max_val) || bucket_count <= 1) {
        return 0;
    }

    if constexpr (std::is_arithmetic_v<T>) {
        long double span = static_cast<long double>(max_val) - static_cast<long double>(min_val);
        long double offset = static_cast<long double>(val) - static_cast<long double>(min_val);
        if (span <= 0.0L || offset <= 0.0L) return 0;
        long double ratio = offset / span;
        if (ratio >= 1.0L) return bucket_count - 1;
        std::size_t idx = static_cast<std::size_t>(ratio * static_cast<long double>(bucket_count));
        return std::min(idx, bucket_count - 1);
    } else {
        (void)val;
        (void)comp;
        return 0;
    }
}

template <typename RandomIt, typename Compare>
void spreadSortArithmetic(RandomIt first, RandomIt last, Compare comp, std::size_t depth) {
    using ValueType = typename std::iterator_traits<RandomIt>::value_type;
    std::size_t n = static_cast<std::size_t>(std::distance(first, last));
    if (n <= 1) return;

    if (n <= 16 || depth >= 16) {
        insertionSortRange(first, last, comp);
        return;
    }

    auto min_it = first;
    auto max_it = first;
    for (auto it = std::next(first); it != last; ++it) {
        if (comp(*it, *min_it)) min_it = it;
        if (comp(*max_it, *it)) max_it = it;
    }

    const ValueType min_val = *min_it;
    const ValueType max_val = *max_it;
    if (!comp(min_val, max_val)) {
        return;
    }

    const std::size_t bucket_count = std::min<std::size_t>(16, std::max<std::size_t>(2, n / 2));
    std::vector<std::vector<ValueType>> buckets(bucket_count);
    for (auto& b : buckets) {
        b.reserve(n / bucket_count + 2);
    }

    for (auto it = first; it != last; ++it) {
        std::size_t idx = computeBucketIndex(*it, min_val, max_val, bucket_count, comp);
        buckets[idx].push_back(std::move(*it));
    }

    auto out = first;
    for (auto& bucket : buckets) {
        if (!bucket.empty()) {
            spreadSortArithmetic(bucket.begin(), bucket.end(), comp, depth + 1);
            for (auto& item : bucket) {
                *out = std::move(item);
                ++out;
            }
        }
    }
}

template <typename RandomIt, typename Compare>
void spreadSortRange(RandomIt first, RandomIt last, Compare comp) {
    using ValueType = typename std::iterator_traits<RandomIt>::value_type;
    std::size_t n = static_cast<std::size_t>(std::distance(first, last));
    if (n <= 1) return;

    if constexpr (std::is_arithmetic_v<ValueType>) {
        spreadSortArithmetic(first, last, comp, 0);
    } else {
        if (n <= 16) {
            insertionSortRange(first, last, comp);
            return;
        }

        std::vector<ValueType> samples(first, last);
        std::sort(samples.begin(), samples.end(), comp);

        const std::size_t bucket_count = std::min<std::size_t>(8, std::max<std::size_t>(2, n / 3));
        std::vector<ValueType> upper_bounds;
        upper_bounds.reserve(bucket_count - 1);
        for (std::size_t b = 1; b < bucket_count; ++b) {
            std::size_t sample_idx = (b * samples.size()) / bucket_count;
            upper_bounds.push_back(samples[sample_idx]);
        }

        std::vector<std::vector<ValueType>> buckets(bucket_count);
        for (auto it = first; it != last; ++it) {
            std::size_t b_idx = 0;
            while (b_idx < upper_bounds.size() && !comp(*it, upper_bounds[b_idx])) {
                ++b_idx;
            }
            buckets[b_idx].push_back(std::move(*it));
        }

        auto out = first;
        for (auto& bucket : buckets) {
            if (!bucket.empty()) {
                spreadSortRange(bucket.begin(), bucket.end(), comp);
                for (auto& item : bucket) {
                    *out = std::move(item);
                    ++out;
                }
            }
        }
    }
}

} // namespace detail

template <typename RandomIt, typename Compare = std::less<typename std::iterator_traits<RandomIt>::value_type>>
void librarySort(RandomIt first, RandomIt last, Compare comp = Compare()) {
    detail::librarySortRange(first, last, comp);
}

template <typename T, typename Compare = std::less<T>>
void librarySort(std::vector<T>& vec, Compare comp = Compare()) {
    detail::librarySortRange(vec.begin(), vec.end(), comp);
}

template <typename T, std::size_t N, typename Compare = std::less<T>>
void librarySort(T (&arr)[N], Compare comp = Compare()) {
    detail::librarySortRange(arr, arr + N, comp);
}

template <typename RandomIt, typename Compare = std::less<typename std::iterator_traits<RandomIt>::value_type>>
void spreadSort(RandomIt first, RandomIt last, Compare comp = Compare()) {
    detail::spreadSortRange(first, last, comp);
}

template <typename T, typename Compare = std::less<T>>
void spreadSort(std::vector<T>& vec, Compare comp = Compare()) {
    detail::spreadSortRange(vec.begin(), vec.end(), comp);
}

template <typename T, std::size_t N, typename Compare = std::less<T>>
void spreadSort(T (&arr)[N], Compare comp = Compare()) {
    detail::spreadSortRange(arr, arr + N, comp);
}

#endif