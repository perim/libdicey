#include "fixp.h"
#include "perf_common.h"

int main(int argc, char **argv)
{
	fixp xs[64];
	fixp ys[64];
	fixp unit[64];
	ivec2 va[64];
	ivec2 vb[64];
	aabb boxes_a[64];
	aabb boxes_b[64];

	for (int i = 0; i < 64; ++i)
	{
		xs[i] = fixp(1.25 + i * 1.5);
		ys[i] = fixp(0.75 + ((i * 13) % 64) * 0.5);
		unit[i] = fixp(-0.95 + (1.90 * i) / 63.0);
		va[i] = ivec2{ xs[i], ys[i] };
		vb[i] = ivec2{ ys[i], xs[(i + 17) & 63] };
		boxes_a[i] = aabb{ va[i], ivec2{ va[i].x + fixp(10), va[i].y + fixp(10) } };
		boxes_b[i] = aabb{ vb[i], ivec2{ vb[i].x + fixp(10), vb[i].y + fixp(10) } };
	}

	int64_t acc = 0;
	constexpr uint64_t arith_ops = 1000000;
	run_perf_median("fixp add", arith_ops, [&]()
	{
		for (uint64_t i = 0; i < arith_ops; ++i)
		{
			acc += (xs[i & 63] + ys[(i * 7) & 63]).val;
		}
	});

	run_perf_median("fixp mul", arith_ops, [&]()
	{
		for (uint64_t i = 0; i < arith_ops; ++i)
		{
			acc += (xs[i & 63] * ys[(i * 7) & 63]).val;
		}
	});

	constexpr uint64_t div_ops = 500000;
	run_perf_median("fixp div", div_ops, [&]()
	{
		for (uint64_t i = 0; i < div_ops; ++i)
		{
			acc += (xs[i & 63] / ys[(i * 7) & 63]).val;
		}
	});

	constexpr uint64_t math_ops = 100000;
	run_perf_median("fixp_sqrt", math_ops, [&]()
	{
		for (uint64_t i = 0; i < math_ops; ++i)
		{
			acc += fixp_sqrt(xs[i & 63]).val;
		}
	});

	run_perf_median("fixp_asin", math_ops, [&]()
	{
		for (uint64_t i = 0; i < math_ops; ++i)
		{
			acc += fixp_asin(unit[i & 63]).val;
		}
	});

	constexpr uint64_t pow_ops = 200000;
	run_perf_median("fixp_pow (exp=10)", pow_ops, [&]()
	{
		for (uint64_t i = 0; i < pow_ops; ++i)
		{
			acc += fixp_pow(unit[i & 63], 10).val;
		}
	});

	run_perf_median("fixp_distance", math_ops, [&]()
	{
		for (uint64_t i = 0; i < math_ops; ++i)
		{
			acc += fixp_distance(va[i & 63], vb[i & 63]).val;
		}
	});

	run_perf_median("fixp_normal", math_ops, [&]()
	{
		for (uint64_t i = 0; i < math_ops; ++i)
		{
			const ivec2 n = fixp_normal(va[i & 63]);
			acc += n.x.val + n.y.val;
		}
	});

	run_perf_median("fixp_overlaps", arith_ops, [&]()
	{
		for (uint64_t i = 0; i < arith_ops; ++i)
		{
			acc += fixp_overlaps(boxes_a[i & 63], boxes_b[i & 63]);
		}
	});

	do_not_optimize(acc);
	return 0;
}
