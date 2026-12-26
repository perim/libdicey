#include "dice.h"
#include "perf_common.h"

// test performance of the derive() call
int main(int argc, char **argv)
{
	seed s(1);
	uint64_t sum = 0;
	constexpr uint64_t ops = 200000;
	run_perf_median("seed::derive", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			const seed s2 = s.derive((int)i, (int)i);
			sum += s2.state;
		}
	});
	do_not_optimize(sum);
	return 0;
}
