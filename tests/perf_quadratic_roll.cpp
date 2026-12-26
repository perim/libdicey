#include "dice.h"
#include "perf_common.h"

int main(int argc, char **argv)
{
	seed s(1);
	uint64_t sum = 0;
	constexpr uint64_t ops = 200000;
	run_perf_median("seed::quadratic_weighted_roll", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			sum += s.quadratic_weighted_roll(21);
		}
	});
	do_not_optimize(sum);
	return 0;
}
