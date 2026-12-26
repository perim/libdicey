#include "dice.h"
#include "perf_common.h"

// test performance of the roll() call
int main(int argc, char **argv)
{
	seed s(1);
	uint64_t sum = 0;
	constexpr uint64_t ops = 500000;
	run_perf_median("seed::roll", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			sum += s.roll((int)(i >> 2), (int)i);
		}
	});
	do_not_optimize(sum);
	return 0;
}
