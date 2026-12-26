#include "direction.h"
#include "perf_common.h"

int main(int argc, char **argv)
{
	int64_t acc = 0;
	constexpr uint64_t ops = 1000000;

	run_perf_median("direction isin", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			acc += isin(static_cast<direction>(i * 137));
		}
	});

	run_perf_median("direction icos", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			acc += icos(static_cast<direction>(i * 137));
		}
	});

	run_perf_median("direction snap", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			acc += snap(static_cast<direction>(i * 137));
		}
	});

	run_perf_median("direction isinr", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			acc += isinr(static_cast<direction>(i * 137), 100 + static_cast<int>(i & 1023));
		}
	});

	run_perf_median("direction icosr", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			acc += icosr(static_cast<direction>(i * 137), 100 + static_cast<int>(i & 1023));
		}
	});

	do_not_optimize(acc);
	return 0;
}
