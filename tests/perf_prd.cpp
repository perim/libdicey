#include "dice.h"
#include "perf_common.h"

// test performance of the prd class
int main(int argc, char **argv)
{
	seed s(1);
	prd p(s, 15); // 1.5% chance
	uint64_t sum = 0;
	constexpr uint64_t ops = 200000;
	run_perf_median("prd::roll", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			if (p.roll()) sum++;
		}
	});
	do_not_optimize(sum);
	return 0;
}
