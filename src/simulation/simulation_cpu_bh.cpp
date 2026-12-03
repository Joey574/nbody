#include "simulation.hpp"

std::chrono::nanoseconds simulation::UpdateCPUBH(const float ft) noexcept {
	auto start = std::chrono::high_resolution_clock::now();

	if (_3d_) {
		_3dtree_.Insert(data_);
		_3dtree_.Acc(data_);
		SumAcc();
		MovePoints(ft);
	}
	else
	{
		tree_.Insert(data_);
		tree_.Acc(data_);
		SumAcc();
		MovePoints(ft);
	}

	

	return std::chrono::high_resolution_clock::now() - start;
}
