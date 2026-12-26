#include "dice.h"
#include "perf_common.h"
#include <numeric>
#include <vector>

// test performance of the roll() and shuffle() calls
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

	run_perf_median("seed::roll (lucky)", ops, [&]()
	{
		for (uint64_t i = 0; i < ops; ++i)
		{
			sum += s.roll(0, (int)i + 1, luck_type::lucky);
		}
	});

	std::vector<int> deck(1000);
	std::iota(deck.begin(), deck.end(), 0);
	constexpr uint64_t shuffle_repeats = 200;
	run_perf_median("seed::shuffle (1000)", shuffle_repeats, [&]()
	{
		for (uint64_t r = 0; r < shuffle_repeats; ++r)
		{
			s.shuffle(deck);
			sum += deck[0];
		}
	});

	do_not_optimize(sum);
	return 0;
}
