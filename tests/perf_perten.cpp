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

	constexpr uint64_t toggle_repeats = 64;
	run_perf_median("perten matrix toggle", toggle_repeats * 128, [&]()
	{
		for (uint64_t r = 0; r < toggle_repeats; r++)
		{
			for (int c = 0; c < 128; c++)
			{
				m.toggle(c, (r + c) & 1);
			}
		}
	});

	perten ps[64];
	perten mods[64];
	for (int i = 0; i < 64; i++)
	{
		ps[i] = perten_from_percent(10 + i * 3);
		mods[i] = perten_from_percent(5 + ((i * 11) % 90));
	}

	uint64_t sum = 0;
	constexpr uint64_t scalar_ops = 1000000;
	run_perf_median("perten_multiply", scalar_ops, [&]()
	{
		for (uint64_t i = 0; i < scalar_ops; i++)
		{
			sum += perten_multiply(ps[i & 63], mods[(i * 7) & 63]).value;
		}
	});

	run_perf_median("perten_increase", scalar_ops, [&]()
	{
		for (uint64_t i = 0; i < scalar_ops; i++)
		{
			sum += perten_increase(ps[i & 63], mods[(i * 7) & 63]).value;
		}
	});

	run_perf_median("perten_reduce", scalar_ops, [&]()
	{
		for (uint64_t i = 0; i < scalar_ops; i++)
		{
			sum += perten_reduce(ps[i & 63], mods[(i * 7) & 63]).value;
		}
	});

	constexpr uint64_t div_ops = 500000;
	run_perf_median("perten_apply_reverse", div_ops, [&]()
	{
		for (uint64_t i = 0; i < div_ops; i++)
		{
			sum += perten_apply_reverse(ps[i & 63], mods[(i * 7) & 63]).value;
		}
	});

	run_perf_median("perten_from_percent", scalar_ops, [&]()
	{
		for (uint64_t i = 0; i < scalar_ops; i++)
		{
			sum += perten_from_percent((int)(i & 127)).value;
		}
	});

	run_perf_median("perten_to_percent", scalar_ops, [&]()
	{
		for (uint64_t i = 0; i < scalar_ops; i++)
		{
			sum += (uint64_t)perten_to_percent(ps[i & 63]);
		}
	});

	do_not_optimize(acc);
	do_not_optimize(sum);

	return 0;
}
