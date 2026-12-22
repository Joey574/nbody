#pragma once
#include "platform.hpp" // IWYU pragma: keep

#include "math.hpp"
#include "vector.hpp"

static inline void apply_vector_force_to_two_g(
    const reg _p1x,
    const reg _p1y,
    const reg _p1m,
    const reg _p2x,
    const reg _p2y,
    const reg _p2m,
    reg& __restrict _a1x,
    reg& __restrict _a1y,
    float* __restrict a2x,
    float* __restrict a2y
) {
    // compute distance squared
    const auto _dx = _p2x - _p1x;
    const auto _dy = _p2y - _p1y;
    const auto _dsq = _epsl + (_dx*_dx) + (_dy*_dy);

    // fast inv sqrt with newton step
    const auto _inv = rsqrtn(_dsq);
    const auto _inv3 = _inv * _inv * _inv;

    // compute intermediate values
    const auto _ivx = _dx * _inv3;
    const auto _ivy = _dy * _inv3;

    // compute and store accelerations
    storeu(a2x, loadu(a2x) - (_ivx * _p1m));
    storeu(a2y, loadu(a2y) - (_ivy * _p1m));

    _a1x += _ivx * _p2m;
    _a1y += _ivy * _p2m;
}

static inline void apply_force_to_two_g(
    float p1x,
    float p1y,
    float p1m,
    float p2x,
    float p2y,
    float p2m,
    float& __restrict a1x,
    float& __restrict a1y,
    float& __restrict a2x,
    float& __restrict a2y
) {
    const float dx = p2x - p1x;
    const float dy = p2y - p1y;
    const float dsq = epsl + (dx*dx) + (dy*dy);

    const float inv = frsqrtn(dsq);
    const float inv3 = inv*inv*inv;

    const float ivx = dx * inv3;
    const float ivy = dy * inv3;

    a1x += ivx * p2m;
    a1y += ivy * p2m;
    a2x -= ivx * p1m;
    a2y -= ivy * p1m;
}
