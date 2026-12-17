#pragma once
#include "data/data.hpp"
#include "quadtree/node.hpp"
#include "quadtree/quad.hpp"

#include <cmath>
#include <utility>

// TODO
// should try to implement this is parrot and see what the perf is

struct quadtree {
    public:
        enum class algo {
            BH, FMM
        };

        // default constructor
        quadtree() noexcept = default;

        // copies
        quadtree(const quadtree& other) noexcept = delete;
        quadtree& operator=(const quadtree& other) noexcept = delete;

        // move constructor
        quadtree(quadtree&& other) noexcept :
            quads_(std::move(other.quads_)),
            nodes_(std::move(other.nodes_)),
            thetasq_(std::exchange(other.thetasq_, 0.0f))
        {}

        // move operator
        quadtree& operator=(quadtree&& other) noexcept {
            if (this == &other) return *this;
            quads_ = std::move(other.quads_);
            nodes_ = std::move(other.nodes_);
            thetasq_ = std::exchange(other.thetasq_, 0);

            return *this;
        }

        // parameterized constructor
        quadtree(float theta) : thetasq_(theta*theta) {}

        void Insert(algo t, const data& d);
        void Acc(algo t, data& d) const;

        float Theta() const noexcept { return std::sqrt(thetasq_); }

    private:
        static constexpr size_t ROOT = 0;

        float thetasq_ = 1.0f;

        quads quads_ = {};
        nodes nodes_ = {};
        std::vector<size_t> parents_;
        std::vector<uint64_t> keys_;

        void InsertPoints(float x, float y, float m);

        size_t Subdivide(size_t node);
        void Propogate();

        void ComputeAccPointSimdBh(
            const float* __restrict px,
            const float* __restrict py,
            float* __restrict ax,
            float* __restrict ay
        ) const;

        void ComputeAccPointBh(
            float px,
            float py,
            float& __restrict ax,
            float& __restrict ay
        ) const;
};
