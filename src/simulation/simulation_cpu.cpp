/*
Author: Joey Soroka
Purpose: Implements nbody direct sum algorithm for the cpu
Comments: Switches update_cpu implementation based on compile time definitions.
Supports both AVX512 and AVX2 explicitly, all others will fall back on omp and
compiler for vectorization
*/

#include "simulation/simulation.hpp"

std::chrono::nanoseconds simulation::UpdateCPU(const float ft) noexcept {
    auto start = std::chrono::high_resolution_clock::now();

    ComputeAcc();
    SumAcc();
    MovePoints(ft);

    return std::chrono::high_resolution_clock::now() - start;
}

/// @brief Generic custom simd update function
/// @return Nanoseconds it took to run update
void simulation::ComputeAcc() noexcept {
    data_.ZeroAcc();

    // aliasing
    const size_t n = data_.Bodies();
    const float* __restrict ma = data_.Mass();
    const float* __restrict px = data_.PosX();
    const float* __restrict py = data_.PosY();
    matrix& __restrict ax = data_.AccX();
    matrix& __restrict ay = data_.AccY();

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        float* __restrict axr = ax.Row(tid);
        float* __restrict ayr = ay.Row(tid);

        #pragma omp for schedule(static)
        for (size_t i = 0; i < n; i++) {
            const float p1x = px[i];
            const float p1y = py[i];
            const float p1m = ma[i];

            const auto _p1x = util::set1(p1x);
            const auto _p1y = util::set1(p1y);
            const auto _p1m = util::set1(p1m);

            auto _a1x = util::zero();
            auto _a1y = util::zero();

            size_t j = i+1;
            const bool j_aligned = j % util::width == 0;

            for (; j+util::last < n; j += util::width) {
                const auto _p2x = j_aligned ? util::load(&px[j]) : util::loadu(&px[j]);
                const auto _p2y = j_aligned ? util::load(&py[j]) : util::loadu(&py[j]);
                const auto _p2m = j_aligned ? util::load(&ma[j]) : util::loadu(&ma[j]);

                util::apply_vector_force_to_two_g(
                    _p1x, _p1y, _p1m,
                    _p2x, _p2y, _p2m,
                    _a1x, _a1y,
                    &axr[j], &ayr[j]
                );
            }

            float a1x = util::hsum(_a1x);
            float a1y = util::hsum(_a1y);

            // remainder handling
            for(; j < n; j++) {
                util::apply_force_to_two_g(
                    p1x, p1y, p1m,
                    px[j], py[j], ma[j],
                    a1x, a1y,
                    axr[j], ayr[j]
                );
            }

            axr[i] += a1x;
            ayr[i] += a1y;
        }
    }
}
