#include "quadtree/quadtree.hpp"
#include "simulation.hpp"

std::chrono::nanoseconds simulation::UpdateCPUBH(const float ft) noexcept {
    auto start = std::chrono::high_resolution_clock::now();

    tree_.Insert(quadtree::algo::BH, data_);
    tree_.Acc(quadtree::algo::BH, data_);
    SumAcc();
    MovePoints(ft);

    return std::chrono::high_resolution_clock::now() - start;
}
