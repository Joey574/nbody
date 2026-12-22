#pragma once
#include "platform.hpp" // IWYU pragma: keep

static inline constexpr float epsl = 1e-12f;

/// @brief Implements fast reverse square root
/// @params x input value
/// @returns reverse square root of x, accuracy depends on underyling system
static inline float frsqrt(float x) noexcept {
    #if defined(__ARM_NEON) || defined(__ARM_NEON__)
        return vget_lane_f32(vrsqrte_f32(vdup_n_f32(x)), 0);
    #elif defined(__SSE__)
        return _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(x)));
    #else
        return 1.0f / std::sqrt(x);
    #endif
}

/// @brief Runs fast reverse square root with newton step
/// @params x input value
/// @returns reverse square root of x with newton step, accuracy depends on underyling system
static inline float frsqrtn(float x) {
    float inv = frsqrt(x);
    return inv * (1.5f - 0.5f * x * inv * inv);
}

/// @brief Checks if float values are near each other
/// @params a value to check
/// @params b value to check
/// @params epsl maximum allowed distance in either direction, defaults to 1e-4f
/// @returns true if values are within epsl of eachother, false otherwise
static inline bool is_near(float a, float b, float epsl = 1e-4f) noexcept {
    return std::abs(a-b) < epsl;
}
