#include "dice.h"
#include "perf_common.h"

// test performance of the roll table boxgacha() call
int main(int argc, char **argv)
{
	seed s(1);
	uint64_t sum = 0;
	const int num = 50000;
	std::vector<int> t(num);
	for (int i = 1; i < num; i++) t[i] = i / num + 1;
	roll_table rt(s, t);
	run_perf("roll_table::boxgacha", num - 1, [&]()
	{
		sum += rt.boxgacha(luck_type::normal, 0);
	});
	do_not_optimize(sum);
	return 0;
}
