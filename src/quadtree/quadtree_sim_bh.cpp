#include "quadtree.hpp"

#include <omp.h>
#include <algorithm>
#include <numeric>
#include <cassert>

void quadtree::InsertBh(const data& d) {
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
        InsertPointsBh(px[b], py[b], ma[b]);
    }

    PropogateBh();
}

void quadtree::AccBh(data& d) const {
    const size_t n = d.Bodies();
    d.AccX().Zero();
    d.AccY().Zero();

    const float* __restrict px = d.PosX();
    const float* __restrict py = d.PosY();

    #pragma omp parallel
    {
        const int tid = omp_get_thread_num();
        assert(tid < d.AccX().Rows());
        assert(tid < d.AccY().Rows());

        float* __restrict ax = d.AccX().Row(tid);
        float* __restrict ay = d.AccY().Row(tid);

        const size_t nblocks = n / util::width;

        #pragma omp for schedule(guided, 16)
        for (size_t b = 0; b < nblocks; b++) {
            const size_t i = b * util::width;
            ComputeAccPointSimdBh(&px[i], &py[i], &ax[i], &ay[i]);
        }

        #pragma omp for schedule(guided, 16)
        for (size_t i = nblocks*util::width; i < n; i++) {
            ComputeAccPointBh(px[i], py[i], ax[i], ay[i]);
        }
    }
}

void quadtree::InsertPointsBh(float x, float y, float m) {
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
        size_t children = SubdivideBh(node);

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

size_t quadtree::SubdivideBh(size_t node) {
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

void quadtree::PropogateBh() {
    float* __restrict nx = nodes_.X();
    float* __restrict ny = nodes_.Y();
    float* __restrict nm = nodes_.M();
    const size_t* __restrict nc = nodes_.C();

    for (size_t k = parents_.size(); k-- > 0;) {
        const size_t node = parents_[k];
        const size_t i = nc[node];

        const float m = nm[i] + nm[i+1] + nm[i+2] + nm[i+3];
        const float x = nx[i]*nm[i] + nx[i+1]*nm[i+1] + nx[i+2]*nm[i+2] + nx[i+3]*nm[i+3];
        const float y = ny[i]*nm[i] + ny[i+1]*nm[i+1] + ny[i+2]*nm[i+2] + ny[i+3]*nm[i+3];

        nm[node] = m;
        nx[node] = m > 0.0f ? x / m : 0.0f;
        ny[node] = m > 0.0f ? y / m : 0.0f;
    }
}

void quadtree::ComputeAccPointBh(
    float px,
    float py,
    float& __restrict ax,
    float& __restrict ay
) const {
    size_t node = ROOT;

    const float* __restrict nx = nodes_.X();
    const float* __restrict ny = nodes_.Y();
    const float* __restrict nm = nodes_.M();

    const size_t* __restrict nn = nodes_.N();
    const size_t* __restrict nc = nodes_.C();

    const float* __restrict qs = quads_.S();

    while(1) {
        const float dx = nx[node] - px;
        const float dy = ny[node] - py;
        const float dsq = dx*dx + dy*dy;

        if (nodes_.IsLeaf(node) || qs[node]*qs[node] < dsq * thetasq_) {
            const float m = nm[node];

            const float soft_dsq = dsq + util::epsl;

            const float inv = util::inv_sqrt(soft_dsq);
            const float inv3 = inv * inv * inv;

            ax += dx * inv3 * m;
            ay += dy * inv3 * m;

            const size_t next = nn[node];
            if (next == 0) {
                break;
            }

            node = next;
        } else {
            node = nc[node];
        }
    }
}

void quadtree::ComputeAccPointSimdBh(
    const float* __restrict px,
    const float* __restrict py,
    float* __restrict ax,
    float* __restrict ay
) const {
    const auto _thetasq = util::set1(thetasq_);
    const auto _px = util::loadu(px);
    const auto _py = util::loadu(py);

    const float* __restrict nx = nodes_.X();
    const float* __restrict ny = nodes_.Y();
    const float* __restrict nm = nodes_.M();

    const size_t* __restrict nn = nodes_.N();
    const size_t* __restrict nc = nodes_.C();

    const float* __restrict qs = quads_.S();

    auto _ax = util::loadu(ax);
    auto _ay = util::loadu(ay);

    auto _node = util::set1i(ROOT);
    auto _active = util::mall();

    while(1) {
        const auto _dx = util::gather(nx, _node) - _px;
        const auto _dy = util::gather(ny, _node) - _py;
        const auto _dsq = _dx*_dx + _dy*_dy;

        const auto _child = util::gather(nc, _node);
        const auto _next = util::gather(nn, _node);
        const auto _s = util::gather(qs, _node);

         // nodes_.IsLeaf(node) || qs[node]*qs[node] < dsq * thetasq_
        const auto _leaf = util::eq0(_child);
        const auto _far = util::lt(_s*_s, _dsq*_thetasq);
        const auto _accept = util::mand(_active, util::mor(_leaf, _far));

        const auto _m = util::gather(nm, _node);
        const auto _inv = util::rsqrt(_dsq + util::_epsl);
        const auto _inv3m = _inv * _inv * _inv * _m;

        _ax = util::madd(_ax, _accept, _dx * _inv3m);
        _ay = util::madd(_ay, _accept, _dy * _inv3m);

        const auto _done = util::mand(_accept, util::eq0(_next));
        _active = util::mnand(_active, _done);
        if (util::mnone(_active)) break;

        const auto _step = util::select(_accept, _next, _child);
        _node = util::select(_active, _step, _node);
    }

    util::storeu(ax, _ax);
    util::storeu(ay, _ay);
}
