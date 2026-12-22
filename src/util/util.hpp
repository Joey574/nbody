#pragma once
#include "platform.hpp" // IWYU pragma: keep

namespace util {

    #include "math.hpp" // IWYU pragma: keep
    #include "kernels.hpp" // IWYU pragma: keep
    #include "alloc.hpp" // IWYU pragma: keep
    #include "morton.hpp" // IWYU pragma: keep
    #include "vector.hpp" // IWYU pragma: keep

    static inline bool insertion_sort_capped(std::vector<uint64_t>& k, size_t max_shifts) noexcept {
        size_t shifts = 0;
        for (size_t i = 1; i < k.size(); i++) {
            const uint64_t v = k[i];
            size_t j = i;
            while (j > 0 && k[j-1] > v) { k[j] = k[j-1]; j--; shifts++; }
            k[j] = v;
            if (shifts > max_shifts) return false;
        }

        return true;
    }
};
