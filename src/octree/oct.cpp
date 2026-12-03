#include "oct.hpp"
#include <util/util.hpp>
#include <cstring>

void oct::push(float x, float y, float z, float s) {
    if (size_ + 1 > capacity_) reserve(capacity_ ? capacity_ * 2 : 64);
    oct_x_[size_] = x;
    oct_y_[size_] = y;
    oct_z_[size_] = z;
    oct_s_[size_] = s;
    size_++;
}

void oct::push_octant(size_t oct, size_t octant) {
    const float size = oct_s_[oct] * 0.5f;
    const float x = static_cast<float>((octant & 1u) ? 0.5f : -0.5f) * size;
    const float y = static_cast<float>(((octant >> 1) & 1u) ? 0.5f : -0.5f) * size;
    const float z = static_cast<float>(((octant >> 2) & 1u) ? 0.5f : -0.5f) * size;
    push(oct_x_[oct] + x, oct_y_[oct] + y, oct_z_[oct] + z, size);
}

void oct::subdivide_and_push(size_t oct, size_t nexts[4], nodes& n) {
    for (size_t i = 0; i < 8; i++) {
        push_octant(oct, i);
        n.PushEmpty(nexts[i]);
    }
}

void oct::reserve(size_t n) {
    if (capacity_ >= n) return;

    const size_t bytes = n * sizeof(float);
    const size_t used = size_ * sizeof(float);

    float* __restrict xs = static_cast<float*>(util::mem_aligned_alloc(bytes));
    float* __restrict ys = static_cast<float*>(util::mem_aligned_alloc(bytes));
    float* __restrict zs = static_cast<float*>(util::mem_aligned_alloc(bytes));
    float* __restrict ss = static_cast<float*>(util::mem_aligned_alloc(bytes));

    if (size_) {
        std::memcpy(xs, oct_x_, used);
        std::memcpy(ys, oct_y_, used);
        std::memcpy(zs, oct_z_, used);
        std::memcpy(ss, oct_s_, used);
    }

    util::mem_aligned_free(oct_s_); oct_s_ = ss;
    util::mem_aligned_free(oct_x_); oct_x_ = xs;
    util::mem_aligned_free(oct_z_); oct_z_ = zs;
    util::mem_aligned_free(oct_y_); oct_y_ = ys;

    capacity_ = n;
}

void oct::clear() {
    size_ = 0;
}

void oct::zero() {
    const size_t bytes = size_ * sizeof(float);

    std::memset(oct_x_, 0, bytes);
    std::memset(oct_y_, 0, bytes);
    std::memset(oct_z_, 0, bytes);
    std::memset(oct_s_, 0, bytes);
}

void oct::cleanup() {
    util::mem_aligned_free(oct_x_); oct_x_ = nullptr;
    util::mem_aligned_free(oct_y_); oct_y_ = nullptr;
    util::mem_aligned_free(oct_z_); oct_z_ = nullptr;
    util::mem_aligned_free(oct_s_); oct_s_ = nullptr;

    size_ = 0;
    capacity_ = 0;
}
