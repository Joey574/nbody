#pragma once
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
    #include <arm_neon.h>
#elif defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
    #include <immintrin.h>
#endif

#ifdef _WIN32
    #include <malloc.h>
#else
    #include <cstdlib>
#endif

#include <algorithm>
#include <cstddef>
#include <string>
#include <cstdint>
#include <vector>

#define MEM_ALIGNMENT 64
static_assert(
    MEM_ALIGNMENT != 0 &&
    (MEM_ALIGNMENT & (MEM_ALIGNMENT - 1)) == 0,
    "MEM_ALIGNMENT must be a power of two"
);
