#include "dice.h"
#include "perf_common.h"
#include <stdio.h>
#include <inttypes.h>

// test performance of the roll table rolls() call
int main(int argc, char **argv)
{
	seed s(1);

	uint64_t sum = 0;
	const std::vector<int> t { 1, 2, 3, 4 };
	roll_table rt(s, t);
	int results[4];
	run_perf("roll_table::rolls", 50000, [&]()
	{
		rt.rolls(4, results, luck_type::normal, 0);
		sum += results[0];
	});
	do_not_optimize(sum);

	linear_roll_table lrt8(s, 8);
	linear_series ls8(s, 8);
	printf("Size of 8 entry LRT=%u LS=%u\n", (unsigned)(sizeof(lrt8) + lrt8.table.size() * sizeof(*lrt8.table.data())), (unsigned)sizeof(ls8));

	linear_roll_table lrt5k(s, 5000);
	linear_series ls5k(s, 5000);
	printf("Size of 5000 entry LRT=%u LS=%u\n", (unsigned)(sizeof(lrt5k) + lrt5k.table.size() * sizeof(*lrt5k.table.data())), (unsigned)sizeof(ls5k));

	sum = 0;
	run_perf("LRT 40k rolls 5k alloc", 40000, [&]() { sum += lrt5k.roll(); });
	do_not_optimize(sum);

	sum = 0;
	run_perf("LS 40k rolls 5k alloc", 40000, [&]() { sum += ls5k.roll(); });
	do_not_optimize(sum);

	const std::vector<int> w5k(5000, 1);
	roll_table rt5k(s, w5k);
	sum = 0;
	run_perf("RT 40k rolls 5k alloc", 40000, [&]() { sum += rt5k.roll(); });
	do_not_optimize(sum);

	linear_series ls4k(s, 4096-1);
	sum = 0;
	run_perf("LS 40k rolls 4k-1 alloc", 40000, [&]() { sum += ls4k.roll(); });
	do_not_optimize(sum);

	std::vector<int> weights(200);
	for (int i = 0; i < 200; i++) weights[i] = 100 + i*50;
	const_roll_table crt(weights);
	std::vector<bool> mask(200, true);
	for (int i = 0; i < 200; i += 4) mask[i] = false;
	filtered_const_roll_table fcrt(weights, mask);
	roll_table drt(s, weights);
	sum = 0;
	run_perf("CRT 400k rolls", 400000, [&]() { sum += crt.roll(s); });
	do_not_optimize(sum);

	sum = 0;
	run_perf("FCRT 400k rolls", 400000, [&]() { sum += fcrt.roll(s); });
	do_not_optimize(sum);

	sum = 0;
	run_perf("DRT 400k rolls", 400000, [&]() { sum += drt.roll(); });
	do_not_optimize(sum);

	return 0;
}
