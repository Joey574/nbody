#include "quadtree.hpp"
#include "util/util.hpp"

#include <assert.h>

void quadtree::Acc(algo t, data& d) const {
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
