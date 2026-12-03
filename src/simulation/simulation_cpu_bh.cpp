#include "simulation.hpp"

std::chrono::nanoseconds simulation::UpdateCPUBH(const float ft) noexcept {
	auto start = std::chrono::high_resolution_clock::now();
	_3dtree_.Insert(data_);
	_3dtree_.Acc(data_);
	SumAcc();
	MovePoints(ft);

	return std::chrono::high_resolution_clock::now() - start;
}
