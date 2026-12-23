#include "simulation.hpp"
#include "util/vector.hpp"
#include <chrono>

void simulation::SumAcc() noexcept {
    // aliasing
    matrix& ax = data_.AccX();
    matrix& ay = data_.AccY();

    const size_t rows = ax.Rows();
    const size_t cols = ax.Cols();
    const size_t last = cols - (cols % util::width);

    float* __restrict axt = ax.Row(0);
    float* __restrict ayt = ay.Row(0);

    #pragma omp parallel
    {
        #pragma omp for schedule(static) nowait
        for (size_t c = 0; c < last; c += util::width) {
            auto _sx = util::load(axt+c);
            auto _sy = util::load(ayt+c);

            for (size_t r = 1; r < rows; r++) {
                _sx += util::load(ax.Row(r) + c);
                _sy += util::load(ay.Row(r) + c);
            }

            util::store(axt+c, _sx);
            util::store(ayt+c, _sy);
        }

        #pragma omp single nowait
        for (size_t c = last; c < cols; c++) {
            float sx = axt[c];
            float sy = ayt[c];

            for (size_t r = 1; r < rows; r++) {
                sx += ax(r, c);
                sy += ay(r, c);
            }

            axt[c] = sx;
            ayt[c] = sy;
        }
    }
}

void simulation::MovePoints(const float ft) noexcept {
    // aliasing
    const size_t n = data_.Bodies();
    float* __restrict px = data_.PosX();
    float* __restrict py = data_.PosY();
    float* __restrict vx = data_.VelX();
    float* __restrict vy = data_.VelY();
    const float* ax = data_.AccX().Row(0);
    const float* ay = data_.AccY().Row(0);

    const auto _ft = util::set1(ft);
    const size_t last = n - (n % util::width);

    #pragma omp parallel
    {
        #pragma omp for schedule(static) nowait
        for (size_t i = 0; i < last; i += util::width) {
            const auto _ax = util::load(ax+i);
            const auto _ay = util::load(ay+i);
            const auto _vx = util::load(vx+i) + _ax * _ft;
            const auto _vy = util::load(vy+i) + _ay * _ft;

            util::store(vx+i, _vx);
            util::store(vy+i, _vy);
            util::store(px+i, util::load(px+i) + _vx * _ft);
            util::store(py+i, util::load(py+i) + _vy * _ft);
        }

        #pragma omp single nowait
        for (size_t i = last; i < n; i++) {
            vx[i] += ax[i] * ft;
            vy[i] += ay[i] * ft;

            px[i] += vx[i] * ft;
            py[i] += vy[i] * ft;
        }
    }
//
//     #pragma omp parallel for schedule(static)
//     for (size_t i = 0; i < last; i += util::width) {
//         const auto _ax = util::load(ax+i);
//         const auto _ay = util::load(ay+i);
//         const auto _vx = util::load(vx+i) + _ax * _ft;
//         const auto _vy = util::load(vy+i) + _ay * _ft;
//
//         util::store(vx+i, _vx);
//         util::store(vy+i, _vy);
//         util::store(px+i, util::load(px+i) + _vx * _ft);
//         util::store(py+i, util::load(py+i) + _vy * _ft);
//     }
//
//     for (size_t i = last; i < n; i++) {
//         vx[i] += ax[i] * ft;
//         vy[i] += ay[i] * ft;
//
//         px[i] += vx[i] * ft;
//         py[i] += vy[i] * ft;
//     }
}

std::chrono::nanoseconds simulation::Update(float ft) {
    switch (backend_) {
        case backend::CPU:
            return UpdateCPU(ft);
        case backend::CPU_BH:
            return UpdateCPUBH(ft);
        default:
            return std::chrono::nanoseconds::zero();
    }
}
