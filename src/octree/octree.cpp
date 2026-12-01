#include "octree.hpp"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <numeric>
#include <omp.h>

void octree::Insert(const data& d) {
    const size_t n = d.Bodies();
    if (!n) return;

    nodes_.Reserve(n * 8);
    octs_.reserve(n * 8);

    nodes_.Clear();
    octs_.clear();
    parents_.clear();

    // alias
    const float* __restrict px = d.PosX();
    const float* __restrict py = d.PosY();
    const float* __restrict pz = d.PosZ();
    const float* __restrict ma = d.Mass();

    auto [minXptr, maxXptr] = std::minmax_element(&px[0], &px[n]);
    auto [minYptr, maxYptr] = std::minmax_element(&py[0], &py[n]);
    auto [minZptr, maxZptr] = std::minmax_element(&pz[0], &pz[n]);
    float minX = *minXptr;
    float maxX = *maxXptr;
    float minY = *minYptr;
    float maxY = *maxYptr;
    float minZ = *minZptr;
    float maxZ = *maxZptr;

    const float rangeX = (maxX)-(minX);
    const float rangeY = (maxY)-(minY);
    const float rangeZ = (maxZ)-(minZ);
    const float sideL = std::max(rangeX, rangeY);
    const float side = std::max(sideL, rangeZ);

    const float scale = side > 0.0f ? 65536.0f / side : 0.0f;
    const float cx = minX + rangeX * 0.5f;
    const float cy = minY + rangeY * 0.5f;
    const float cz = minZ + rangeZ * 0.5f;
    const float ox = cx - side * 0.5f;
    const float oy = cy - side * 0.5f;
    const float oz = cz - side * 0.5f;

    octs_.push(cx, cy, cz, side);
    nodes_.PushEmpty(0);

    if (keys_.size() != n) {
        keys_.resize(n);
        std::iota(keys_.begin(), keys_.end(), 0);
    }

    #pragma omp parallel for schedule(static)
    for (size_t i = 0; i < n; i++) {
        const size_t b = keys_[i] & 0xFFFFFFFFu;
        uint32_t ix = (uint32_t)std::clamp((px[b] - ox) * scale, 0.0f, 65535.0f);
        uint32_t iy = (uint32_t)std::clamp((py[b] - oy) * scale, 0.0f, 65535.0f);
        uint32_t iz = (uint32_t)std::clamp((pz[b] - oz) * scale, 0.0f, 65535.0f);

        // FIXME
        uint32_t code = util::part1By1(ix) | (util::part1By1(iy) << 1) | (util::part1By1(iz) << 2);
        keys_[i] = ((uint64_t)code << 32) | (uint32_t)i;
    }

    if (!util::insertion_sort_capped(keys_, 8 * n)) {
        std::sort(keys_.begin(), keys_.end());
    }

    for (size_t i = 0; i < n; i++) {
        const size_t b = keys_[i] & 0xFFFFFFFFu;
        InsertPoints(px[b], py[b], pz[b], ma[b]);
    }

    Propogate();
}

void octree::InsertPoints(float x, float y, float z, float m) {
    size_t node = ROOT;

    while (nodes_.IsBranch(node)) {
        size_t octant = octs_.find_octant(node, x, y, z);
        node = nodes_.C()[node] + octant;
    }

    if (nodes_.IsEmpty(node)) {
        nodes_.Set(node, x, y, z, m);
        return;
    }

    float nx = nodes_.X()[node];
    float ny = nodes_.Y()[node];
    float nz = nodes_.Z()[node];
    float nm = nodes_.M()[node];

    // handle edge case of same position
    if (nx == x && ny == y && nz == z) {
        nodes_.M()[node] += m;
        return;
    }

    while (1) {
        size_t children = Subdivide(node);

        size_t q1 = octs_.find_octant(node, nx, ny, nz);
        size_t q2 = octs_.find_octant(node, x, y, z);

        if (q1 == q2) {
            node = children + q1;
        }
        else {
            size_t n1 = children + q1;
            size_t n2 = children + q2;

            nodes_.Set(n1, nx, ny, nz, nm);
            nodes_.Set(n2, x, y, z, m);
            return;
        }
    }
}

size_t octree::Subdivide(size_t node) {
    parents_.push_back(node);
    size_t children = nodes_.Size();
    nodes_.C()[node] = children;

    size_t nexts[8] = {
        children + 1,
        children + 2,
        children + 3,
        children + 4,
        children + 5,
        children + 6,
        children + 7,
        nodes_.N()[node]
    };

    octs_.subdivide_and_push(node, nexts, nodes_);
    return children;
}

void octree::Propogate() {
    float* __restrict nx = nodes_.X();
    float* __restrict ny = nodes_.Y();
    float* __restrict nz = nodes_.Z();
    float* __restrict nm = nodes_.M();
    const size_t* __restrict nc = nodes_.C();

    for (size_t k = parents_.size(); k-- > 0;) {
        const size_t node = parents_[k];
        const size_t i = nc[node];

        const float m = nm[i] + nm[i + 1] + nm[i + 2] + nm[i + 3] + nm[i + 4] + nm[i + 5] + nm[i + 6] + nm[i + 7];
        const float x = nx[i] * nm[i] + nx[i + 1] * nm[i + 1] + nx[i + 2] * nm[i + 2] + nx[i + 3] * nm[i + 3] + nx[i + 4] * nm[i + 4] + nx[i + 5] * nm[i + 5] + nx[i + 6] * nm[i + 6] + nx[i + 7] * nm[i + 7];
        const float y = ny[i] * nm[i] + ny[i + 1] * nm[i + 1] + ny[i + 2] * nm[i + 2] + ny[i + 3] * nm[i + 3] + ny[i + 4] * nm[i + 4] + ny[i + 5] * nm[i + 5] + ny[i + 6] * nm[i + 6] + ny[i + 7] * nm[i + 7];
        const float z = nz[i] * nm[i] + nz[i + 1] * nm[i + 1] + nz[i + 2] * nm[i + 2] + nz[i + 3] * nm[i + 3] + nz[i + 4] * nm[i + 4] + nz[i + 5] * nm[i + 5] + nz[i + 6] * nm[i + 6] + nz[i + 7] * nm[i + 7];

        nm[node] = m;
        nx[node] = m > 0.0f ? x / m : 0.0f;
        ny[node] = m > 0.0f ? y / m : 0.0f;
        nz[node] = m > 0.0f ? z / m : 0.0f;
    }
}
