#pragma once
#include "platform.hpp" // IWYU pragma: keep

/// @brief returns size rounded up to MEM_ALIGNMENT
/// @params size the input value
/// @returns size rounded up to MEM_ALIGNMENT
static inline size_t aligned_size(size_t size) {
    return (size + (MEM_ALIGNMENT - 1)) & ~(MEM_ALIGNMENT - 1);
}

/// @brief Allocates memory aligned to MEM_ALIGNMENT
/// @params bytes Number of workable bytes to allocate
/// @returns Pointer to aligned memory of at least bytes, or nullptr if failed
static inline void* mem_aligned_alloc(size_t bytes) {
    if (bytes == 0) return nullptr;
    const size_t n = aligned_size(bytes);

    #ifdef _WIN32
        return _aligned_malloc(n, MEM_ALIGNMENT);
    #else
        return aligned_alloc(MEM_ALIGNMENT, n);
    #endif
}

// automatically handles freeing alligned bytes

/// @brief Frees aligned memory
/// @params ptr Aligned memory region to free
static inline void mem_aligned_free(void* ptr) {
    #ifdef _WIN32
        _aligned_free(ptr);
    #else
        free(ptr);
    #endif
}
