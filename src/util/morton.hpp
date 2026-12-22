#pragma once
#include "platform.hpp" // IWYU pragma: keep

// https://stackoverflow.com/questions/30539347/2d-morton-code-encode-decode-64bits
/// @brief Interleaves bit values such that abcdef becomes 0a0b0c
/// @params v Value to interleave
/// @returns interleaved bits of v
static inline uint32_t part1By1(uint32_t v) {
    v &= 0x0000FFFF;
    v = (v | (v << 8)) & 0x00FF00FF;
    v = (v | (v << 4)) & 0x0F0F0F0F;
    v = (v | (v << 2)) & 0x33333333;
    v = (v | (v << 1)) & 0x55555555;
    return v;
}

// https://stackoverflow.com/questions/1024754/how-to-compute-a-3d-morton-number-interleave-the-bits-of-3-ints
/// @brief Interleaves bit values such that abcdef becomes 00a00b
/// @params v Value to interleave
/// @returns interleaved bits of v
static inline uint32_t part1By2(uint32_t v) {
    v &= 0x000003FF;
    v = (v | (v << 16)) & 0x030000FF;
    v = (v | (v <<  8)) & 0x0300F00F;
    v = (v | (v <<  4)) & 0x030C30C3;
    v = (v | (v <<  2)) & 0x09249249;
    return v;
}

static inline uint32_t quantize(float v, float origin, float scale, float maxCell) {
    return (uint32_t)std::clamp((v - origin) * scale, 0.0f, maxCell);
}

static inline uint64_t packKey(uint32_t code, uint32_t data) {
    return ((uint64_t)code << 32) | data;
}

static inline uint32_t keyCode(uint64_t key) { return (uint32_t)(key >> 32); }
static inline uint32_t keyData(uint64_t key) { return (uint32_t)(key & 0xFFFFFFFFu); }

static inline uint32_t mortonCode2D(uint32_t ix, uint32_t iy) {
    return part1By1(ix) | (part1By1(iy) << 1);
}

/// @brief
/// @params x
/// @params y
/// @params ox Origin X value
/// @params oy Origin Y value
/// @params scale
/// @params data
/// @returns
static inline uint64_t mortonCode2D(float x, float y, float ox, float oy, float scale, uint32_t data) {
    const uint32_t ix = quantize(x, ox, scale, 65535.0f);
    const uint32_t iy = quantize(y, oy, scale, 65535.0f);
    return packKey(mortonCode2D(ix, iy), data);
}

static inline uint32_t mortonCode3D(uint32_t ix, uint32_t iy, uint32_t iz) {
    return part1By2(ix) | (part1By2(iy) << 1) | (part1By2(iz) << 2);
}

static inline uint64_t mortonCode3D(float x, float y, float z, float ox, float oy, float oz, float scale, uint32_t data) {
    const uint32_t ix = quantize(x, ox, scale, 1023.0f);
    const uint32_t iy = quantize(y, oy, scale, 1023.0f);
    const uint32_t iz = quantize(z, oz, scale, 1023.0f);
    return packKey(mortonCode3D(ix, iy, iz), data);
}
