#include "dice.h"
#include "perf_common.h"

// test performance of the unique_rolls() call
int main(int argc, char **argv)
{
	seed s(1);
	uint64_t sum = 0;
	const std::vector<int> t { 1, 2, 3, 4 };
	roll_table rt(s, t);
	int results[4];
	constexpr uint64_t ops = 50000;
	run_perf_median("roll_table::unique_rolls", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			rt.unique_rolls(4, results, luck_type::normal, 0, 0);
			sum += results[0];
		}
	}, 5, 1);
	do_not_optimize(sum);
	return 0;
}
