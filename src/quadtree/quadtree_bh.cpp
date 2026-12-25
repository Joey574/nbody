#include "quadtree.hpp"
#include "util/vector.hpp"

#include <omp.h>
#include <cassert>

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

        const size_t last = n - (n % util::width);

        #pragma omp for schedule(guided, 16) nowait
        for (size_t i = 0; i < last; i += util::width) {
            ComputeAccPointSimdBh(&px[i], &py[i], &ax[i], &ay[i]);
        }

        #pragma omp single nowait
        for (size_t i = last; i < n; i++) {
            ComputeAccPointBh(px[i], py[i], ax[i], ay[i]);
        }
    }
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

    float lax = 0.0f;
    float lay = 0.0f;

    while(1) {
        const float dx = nx[node] - px;
        const float dy = ny[node] - py;
        const float dsq = dx*dx + dy*dy + util::epsl;

        if (nodes_.IsLeaf(node) || qs[node]*qs[node] < dsq * thetasq_) {
            const float m = nm[node];

            const float inv = util::frsqrtn(dsq);
            const float inv3m = inv * inv * inv * m;

            lax += dx * inv3m;
            lay += dy * inv3m;

            const size_t next = nn[node];
            if (next == 0) {
                break;
            }

            node = next;
        } else {
            node = nc[node];
        }
    }

    ax = lax;
    ay = lay;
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
        const auto _dsq = _dx*_dx + _dy*_dy + util::_epsl;

        const auto _child = util::gather(nc, _node);
        const auto _next = util::gather(nn, _node);
        const auto _s = util::gather(qs, _node);

         // nodes_.IsLeaf(node) || qs[node]*qs[node] < dsq * thetasq_
        const auto _leaf = util::eq0(_child);
        const auto _far = util::lt(_s*_s, _dsq*_thetasq);
        const auto _accept = util::mand(_active, util::mor(_leaf, _far));

        const auto _m = util::gather(nm, _node);
        const auto _inv = util::rsqrtn(_dsq);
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
