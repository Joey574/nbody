#include "oct.hpp"
#include "Nodes3D.hpp"
#include "data/data.hpp"

#include <cmath>
#include <utility>
#include <vector>

class octree {
    public:
        // default constructor
        octree() noexcept = default;

        // copies
        octree(const octree& other) noexcept = delete;
        octree& operator=(const octree& other) noexcept = delete;

        // move constructor
        octree(octree&& other) noexcept :
            octs_(std::move(other.octs_)),
            nodes_(std::move(other.nodes_)),
            thetasq_(std::exchange(other.thetasq_, 0.0f))
        {}

        // move operator
        octree& operator=(octree&& other) noexcept {
            if (this == &other) return *this;
            octs_ = std::move(other.octs_);
            nodes_ = std::move(other.nodes_);
            thetasq_ = std::exchange(other.thetasq_, 0);

            return *this;
        }

        // parameterized constructor
        octree(float theta) : thetasq_(theta*theta) {}

        void Insert(const data& d);
        void Acc(data& d) const;

        float Theta() const noexcept { return std::sqrt(thetasq_); }

    private:
        static constexpr size_t ROOT = 0;

        float thetasq_ = 1.0f;

        oct octs_ = {};
        Nodes3D nodes_ = {};
        std::vector<size_t> parents_;
        std::vector<uint64_t> keys_;

        void InsertPoints(float x, float y, float z, float m);

        size_t Subdivide(size_t node);
        void Propogate();

        void ComputeAccPointSimd(
            const float* __restrict px,
            const float* __restrict py,
            const float* __restrict pz,
            float* __restrict ax,
            float* __restrict ay,
            float* __restrict az
        ) const;

        void ComputeAccPoint(
            float px,
            float py,
            float pz,
            float& __restrict ax,
            float& __restrict ay,
            float& __restrict az
        ) const;
};
