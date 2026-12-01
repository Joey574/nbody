#pragma once
#include <utility>
#include <cstddef>

struct Nodes3D {
    public:
        // default constructor
        Nodes3D() = default;

        // copies
        Nodes3D(const Nodes3D& other) noexcept = delete;
        Nodes3D& operator=(const Nodes3D& other) noexcept = delete;

        // move constructor
        Nodes3D(Nodes3D&& other) noexcept :
            size_(std::exchange(other.size_, 0)),
            capacity_(std::exchange(other.capacity_, 0)),
            node_x_(std::exchange(other.node_x_, nullptr)),
            node_y_(std::exchange(other.node_y_, nullptr)),
            node_z_(std::exchange(other.node_z_, nullptr)),
            node_m_(std::exchange(other.node_m_, nullptr)),
            node_next_(std::exchange(other.node_next_, nullptr)),
            node_children_(std::exchange(other.node_children_, nullptr))
        {}

        // move operator
        Nodes3D& operator=(Nodes3D&& other) noexcept {
            if (this == &other) return *this;
            Cleanup();

            size_ = std::exchange(other.size_, 0);
            capacity_ = std::exchange(other.capacity_, 0);
            node_x_ = std::exchange(other.node_x_, nullptr);
            node_y_ = std::exchange(other.node_y_, nullptr);
            node_z_ = std::exchange(other.node_z_, nullptr);
            node_m_ = std::exchange(other.node_m_, nullptr);
            node_next_ = std::exchange(other.node_next_, nullptr);
            node_children_ = std::exchange(other.node_children_, nullptr);
            return *this;
        }

        // parameterized constructor
        Nodes3D(size_t n) { Reserve(n); }

        void Reserve(size_t n);

        void Clear();
        void Zero();

        void Push(float x, float y, float z, float m);
        void Push(float x, float y, float m);
        void PushEmpty(size_t next);

        void Set(size_t i, float x, float y, float z, float m);
        void Set(size_t i, float x, float y, float m);

        inline bool IsLeaf(size_t i) const { return node_children_[i] == 0; }
        inline bool IsBranch(size_t i) const { return node_children_[i] != 0; }
        inline bool IsEmpty(size_t i) const { return node_m_[i] == 0; }

        inline size_t Size() const { return size_; }
        inline const float* __restrict X() const { return node_x_; }
        inline const float* __restrict Y() const { return node_y_; }
        inline const float* __restrict Z() const { return node_z_; }
        inline const float* __restrict M() const { return node_m_; }
        inline const size_t* __restrict N() const { return node_next_; }
        inline const size_t* __restrict C() const { return node_children_; }

        inline float* __restrict X() { return node_x_; }
        inline float* __restrict Y() { return node_y_; }
        inline float* __restrict Z() { return node_z_; }
        inline float* __restrict M() { return node_m_; }
        inline size_t* __restrict N() { return node_next_; }
        inline size_t* __restrict C() { return node_children_; }

        ~Nodes3D() { Cleanup(); }
    private:
        size_t size_ = 0;
        size_t capacity_ = 0;

        float* __restrict node_x_ = nullptr;
        float* __restrict node_y_ = nullptr;
        float* __restrict node_z_ = nullptr;
        float* __restrict node_m_ = nullptr;
        size_t* __restrict node_next_ = nullptr;
        size_t* __restrict node_children_ = nullptr;

        void Cleanup();
};
