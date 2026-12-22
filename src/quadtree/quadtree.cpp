#include "quadtree.hpp"

#include <numeric>

void quadtree::Acc(data& d) const {
    switch (type_) {
        case Type::BH:
            return AccBh(d);
        case Type::FMM:
            return AccFmm(d);
    }
}

void quadtree::Insert(const data& d) {
    const size_t n = d.Bodies();
    if (!n) return;

    nodes_.Reserve(n*4);
    quads_.reserve(n*4);

    nodes_.Clear();
    quads_.clear();
    parents_.clear();

    // alias
    const float* __restrict px = d.PosX();
    const float* __restrict py = d.PosY();
    const float* __restrict ma = d.Mass();

    auto [minXptr, maxXptr] = std::minmax_element(&px[0], &px[n]);
    auto [minYptr, maxYptr] = std::minmax_element(&py[0], &py[n]);
    float minX = *minXptr;
    float maxX = *maxXptr;
    float minY = *minYptr;
    float maxY = *maxYptr;

    const float rangeX = (maxX) - (minX);
    const float rangeY = (maxY) - (minY);
    const float side = std::max(rangeX, rangeY);

    const float scale = side > 0.0f ? 65536.0f / side : 0.0f;
    const float cx = minX + rangeX * 0.5f;
    const float cy = minY + rangeY * 0.5f;
    const float ox = cx - side * 0.5f;
    const float oy = cy - side * 0.5f;

    quads_.push(cx, cy, side);
    nodes_.PushEmpty(0);

    if (keys_.size() != n) {
        keys_.resize(n);
        std::iota(keys_.begin(), keys_.end(), 0);
    }

    // morton code sort
    #pragma omp parallel for simd schedule(static)
    for (size_t i = 0; i < n; i++) {
        const uint32_t b = util::keyData(keys_[i]);
        keys_[i] = util::mortonCode2D(px[b], py[b], ox, oy, scale, b);
    }

    if (!util::insertion_sort_capped(keys_, 8 * n)) {
        std::sort(keys_.begin(), keys_.end());
    }

    for (size_t i = 0; i < n; i++) {
        const size_t b = util::keyData(keys_[i]);
        InsertPoint(px[b], py[b], ma[b]);
    }

    switch (type_) {
        case Type::BH:
            return PropogateBh();
        case Type::FMM:
            return PropogateFmm();
    }
}

void quadtree::InsertPoint(float x, float y, float m) {
    size_t node = ROOT;

    while (nodes_.IsBranch(node)) {
        size_t quadrant = quads_.find_quadrant(node, x, y);
        node = nodes_.C()[node] + quadrant;
    }

    if (nodes_.IsEmpty(node)) {
        nodes_.Set(node, x, y, m);
        return;
    }

    float nx = nodes_.X()[node];
    float ny = nodes_.Y()[node];
    float nm = nodes_.M()[node];

    // handle edge case of same position
    if (nx == x && ny == y) {
        nodes_.M()[node] += m;
        return;
    }

    while(1) {
        size_t children = Subdivide(node);

        size_t q1 = quads_.find_quadrant(node, nx, ny);
        size_t q2 = quads_.find_quadrant(node, x, y);

        if (q1 == q2) {
            node = children + q1;
        } else {
            size_t n1 = children + q1;
            size_t n2 = children + q2;

            nodes_.Set(n1, nx, ny, nm);
            nodes_.Set(n2, x, y, m);
            return;
        }
    }
}

size_t quadtree::Subdivide(size_t node) {
    parents_.push_back(node);
    size_t children = nodes_.Size();
    nodes_.C()[node] = children;

    size_t nexts[4] = {
        children + 1,
        children + 2,
        children + 3,
        nodes_.N()[node]
    };

    quads_.subdivide_and_push(node, nexts, nodes_);
    return children;
}
