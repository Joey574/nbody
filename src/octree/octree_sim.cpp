#include "octree.hpp"
#include <util/util.hpp>

#include <assert.h>

void octree::Acc(data& d) const {
    const size_t n = d.Bodies();
    d.AccX().Zero();
    d.AccY().Zero();
    d.AccZ().Zero();

    const float* __restrict px = d.PosX();
    const float* __restrict py = d.PosY();
    const float* __restrict pz = d.PosZ();

#pragma omp parallel
    {
        const int tid = omp_get_thread_num();
        assert(tid < d.AccX().Rows());
        assert(tid < d.AccY().Rows());
        assert(tid < d.AccZ().Rows());

        float* __restrict ax = d.AccX().Row(tid);
        float* __restrict ay = d.AccY().Row(tid);
        float* __restrict az = d.AccZ().Row(tid);

        const size_t nblocks = n / util::width;

#pragma omp for schedule(guided, 16)
        for (size_t b = 0; b < nblocks; b++) {
            const size_t i = b * util::width;
            ComputeAccPointSimd(&px[i], &py[i], &pz[i], &ax[i], &ay[i], &az[i]);
        }

#pragma omp for schedule(guided, 16)
        for (size_t i = nblocks * util::width; i < n; i++) {
            ComputeAccPoint(px[i], py[i], pz[i], ax[i], ay[i], az[i]);
        }
    }
}

void octree::ComputeAccPoint(
    float px,
    float py,
    float pz,
    float& __restrict ax,
    float& __restrict ay,
    float& __restrict az
) const {
    size_t node = ROOT;

    const float* __restrict nx = nodes_.X();
    const float* __restrict ny = nodes_.Y();
    const float* __restrict nz = nodes_.Z();
    const float* __restrict nm = nodes_.M();

    const size_t* __restrict nn = nodes_.N();
    const size_t* __restrict nc = nodes_.C();

    const float* __restrict qs = octs_.S();

    while (1) {
        const float dx = nx[node] - px;
        const float dy = ny[node] - py;
        const float dz = ny[node] - pz;
        const float dsq = dx * dx + dy * dy + dz * dz;

        if (nodes_.IsLeaf(node) || qs[node] * qs[node] < dsq * thetasq_) {
            const float m = nm[node];

            const float soft_dsq = dsq + util::epsl;

            const float inv = util::inv_sqrt(soft_dsq);
            const float inv3 = inv * inv * inv;

            ax += dx * inv3 * m;
            ay += dy * inv3 * m;
            az += dz * inv3 * m;

            const size_t next = nn[node];
            if (next == 0) {
                break;
            }

            node = next;
        }
        else {
            node = nc[node];
        }
    }
}

void octree::ComputeAccPointSimd(
    const float* __restrict px,
    const float* __restrict py,
    const float* __restrict pz,
    float* __restrict ax,
    float* __restrict ay,
    float* __restrict az
) const {
    const auto _thetasq = util::set1(thetasq_);
    const auto _px = util::loadu(px);
    const auto _py = util::loadu(py);
    const auto _pz = util::loadu(pz);

    const float* __restrict nx = nodes_.X();
    const float* __restrict ny = nodes_.Y();
    const float* __restrict nz = nodes_.Z();
    const float* __restrict nm = nodes_.M();

    const size_t* __restrict nn = nodes_.N();
    const size_t* __restrict nc = nodes_.C();

    const float* __restrict qs = octs_.S();

    auto _ax = util::loadu(ax);
    auto _ay = util::loadu(ay);
    auto _az = util::loadu(az);

    auto _node = util::set1i(ROOT);
    auto _active = util::mall();

    while (1) {
        const auto _dx = util::gather(nx, _node) - _px;
        const auto _dy = util::gather(ny, _node) - _py;
        const auto _dz = util::gather(ny, _node) - _pz;
        const auto _dsq = _dx * _dx + _dy * _dy + _dz * _dz;

        const auto _child = util::gather(nc, _node);
        const auto _next = util::gather(nn, _node);
        const auto _s = util::gather(qs, _node);

        // nodes_.IsLeaf(node) || qs[node]*qs[node] < dsq * thetasq_
        const auto _leaf = util::eq0(_child);
        const auto _far = util::lt(_s * _s, _dsq * _thetasq);
        const auto _accept = util::mand(_active, util::mor(_leaf, _far));

        const auto _m = util::gather(nm, _node);
        const auto _inv = util::rsqrt(_dsq + util::_epsl);
        const auto _inv3m = _inv * _inv * _inv * _m;

        _ax = util::madd(_ax, _accept, _dx * _inv3m);
        _ay = util::madd(_ay, _accept, _dy * _inv3m);
        _az = util::madd(_az, _accept, _dz * _inv3m);

        const auto _done = util::mand(_accept, util::eq0(_next));
        _active = util::mnand(_active, _done);
        if (util::mnone(_active)) break;

        const auto _step = util::select(_accept, _next, _child);
        _node = util::select(_active, _step, _node);
    }

    util::storeu(ax, _ax);
    util::storeu(ay, _ay);
    util::storeu(az, _az);
}
