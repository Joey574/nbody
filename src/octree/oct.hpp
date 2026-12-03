#pragma once
#include "util/node.hpp"

#include <utility>
#include <cstddef>

class oct {
public:
    // default constructor
    oct() = default;

    // copies
    oct(const oct& other) noexcept = delete;
    oct& operator=(const oct& other) noexcept = delete;

    // move constructor
    oct(oct&& other) noexcept :
        size_(std::exchange(other.size_, 0)),
        capacity_(std::exchange(other.capacity_, 0)),
        oct_x_(std::exchange(other.oct_x_, nullptr)),
        oct_y_(std::exchange(other.oct_y_, nullptr)),
        oct_z_(std::exchange(other.oct_z_, nullptr)),
        oct_s_(std::exchange(other.oct_s_, nullptr))
    {
    }

    // move operator
    oct& operator=(oct&& other) noexcept {
        if (this == &other) return *this;
        cleanup();

        size_ = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
        oct_x_ = std::exchange(other.oct_x_, nullptr);
        oct_y_ = std::exchange(other.oct_y_, nullptr);
        oct_z_ = std::exchange(other.oct_z_, nullptr);
        oct_s_ = std::exchange(other.oct_s_, nullptr);

        return *this;
    }

    oct(size_t n) { reserve(n); }

    void reserve(size_t n);

    void clear();
    void zero();

    void push(float x, float y, float z, float s);

    void push_octant(size_t oct, size_t octrant);
    void subdivide_and_push(size_t oct, size_t nexts[8], nodes& n);

    inline size_t find_octant(size_t i, float x, float y, float z) const {
        return static_cast<size_t>(z > oct_z_[i]) << 2 | static_cast<size_t>(y > oct_y_[i]) << 1 | static_cast<size_t>(x > oct_x_[i]);
    }

    inline size_t size() const { return size_; }
    inline const float* __restrict X() const { return oct_x_; }
    inline const float* __restrict Y() const { return oct_y_; }
    inline const float* __restrict Z() const { return oct_z_; }
    inline const float* __restrict S() const { return oct_s_; }

    inline float* __restrict X() { return oct_x_; }
    inline float* __restrict Y() { return oct_y_; }
    inline float* __restrict Z() { return oct_z_; }
    inline float* __restrict S() { return oct_s_; }

    ~oct() { cleanup(); }
private:
    size_t size_ = 0;
    size_t capacity_ = 0;
    float* __restrict oct_x_ = nullptr;
    float* __restrict oct_y_ = nullptr;
    float* __restrict oct_z_ = nullptr;
    float* __restrict oct_s_ = nullptr;

    void cleanup();
};