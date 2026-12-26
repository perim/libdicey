#include "perten.h"
#include "perf_common.h"

static perten a = perten_empty;

int main(int argc, char **argv)
{
	lazy_conditional_matrix<128, 128> m;

	constexpr uint64_t mod_repeats = 64;
	run_perf_median("perten matrix modify", mod_repeats * 128 * 128, [&]()
	{
		for (uint64_t r = 0; r < mod_repeats; r++)
		{
			for (int i = 0; i < 128; i++)
			{
				for (int j = 0; j < 128; j++)
				{
					m.modify(i, j, perten{140});
				}
			}
		}
	});

	perten acc = perten_empty;
	constexpr uint64_t apply_repeats = 16;
	run_perf_median("perten matrix apply", apply_repeats * 128 * 128 * 3, [&]()
	{
		for (uint64_t r = 0; r < apply_repeats; r++)
		{
			for (int i = 0; i < 128; i++)
			{
				perten p = perten_empty;
				for (int j = 0; j < 128; j++) p += perten_apply(a, m.row(j));
				for (int j = 0; j < 128; j++) p += perten_apply(a, m.row(j));
				for (int j = 0; j < 128; j++) p += perten_apply(a, m.row(j));
				acc += p;
			}
		}
	});
	do_not_optimize(acc);

	return 0;
}
