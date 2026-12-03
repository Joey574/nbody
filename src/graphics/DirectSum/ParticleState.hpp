#pragma once
#include <cstddef>

struct alignas(16) ParticleState {
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
};

static_assert(sizeof(ParticleState) == 32);
static_assert(alignof(ParticleState) == 16);
static_assert(offsetof(ParticleState, x) == 0);
static_assert(offsetof(ParticleState, y) == 4);
static_assert(offsetof(ParticleState, z) == 8);
static_assert(offsetof(ParticleState, vx) == 12);
static_assert(offsetof(ParticleState, vy) == 16);
static_assert(offsetof(ParticleState, vz) == 20);
