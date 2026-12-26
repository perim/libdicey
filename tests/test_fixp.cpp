#include "fixp.h"

#include <assert.h>
#include <stdio.h>
#include <cstdint>
#include <cmath>
#include <limits.h>

static inline double dotf(ivec2 a, ivec2 b) { return a.x.todouble() * b.x.todouble() + a.y.todouble() * b.y.todouble(); }

int main()
{
	fixp f1 = 1;
	fixp f2 = 1.5;
	fixp f3 = 1.75f;
	fixp fdiv = f1 / f3;
	assert(fdiv == 0.571428571);
	fixp f4;
	assert(f1 != f2 && f2 != f3 && f1 != f3 && f1 != f4);
	assert(f1 == 1 && f2 == 1.5 && f3 == 1.75f && f4 == 0 && f4 == 0.0f);
	assert(f2 > f1);
	assert(f1 < f2);
	assert(f2 >= f1);
	assert(f1 <= f2);
	assert(f1 == f1);
	assert(f1 != f2);

	fixp f314 = 3.14f;
	assert(f314.tofloat() > 3.13f);
	assert(f314.tofloat() < 3.15f);

	fixp f10 = 10;
	assert(f10 / f1 == f10);
	assert(f10 / f1 == 10);
	fixp f5 = 2;
	assert(f10 / f5 == 5);
	assert(f1 / f1 == 1);

	fixp fl1 = 40.000000;
	fixp fl2 = 56.568542;
	fixp fll = fl1 / fl2;
	fixp fres = 0.707107;
	assert(fll >= fres - fres * 0.1 && fll <= fres + fres * 0.1);

	assert(f1.tofloat() == 1.0f);
	assert(f1.todouble() == 1.0);
	assert(f1.toint() == 1);
	assert(f2.toint() == 1); // round down
	assert(f3.toint() == 1); // always
	assert(f4.toint() == 0);
	assert(f1 + f4 == 1);
	assert(f1 + 1 == 2);
	assert(f1 - 1 == 0);
	assert(f4 - 0 == 0);
	assert(f1 * 4 == 4);

	fixp fn1 = -2;
	fixp fn2 = -16;
	assert(fn2 - fn1 == -14);
	assert(fn2 + fn1 == -18);
	assert(fn2 * fn1 == 32);
	assert(fn2 / fn1 == 8);

	aabb a;
	a.min = { 0, 0 };
	a.max = { 40, 40 };
	aabb b { { 30, 30 }, { 45, 45 } };
	aabb c = { { 330, 330 }, { 345, 345 } };

	assert(fixp_overlaps(a, b));
	assert(!fixp_overlaps(a, c));

	assert(fixp_intersect(f10, f5) == 10.0/(10.0-2.0));
	assert(fixp_dot(a.min, a.max) == dotf(a.min, a.max)); //a.min.x * a.max.x + a.min.y * a.max.y);
	assert(fixp_pow(f5, 1) == 2);
	assert(fixp_pow(f5, 2) == 4);
	assert(fixp_pow(0, 5) == 0);
	assert(fixp_pow(f5, 0) == 1);
	assert(fixp_pow(fn1, 2) == 4);
	assert(fixp_pow(fn1, 3) == -8);
	assert(fixp_pow(fn1, 0) == 1);
	assert(fixp_pow(f5, -1).val == INT64_MAX); // Saturates on large exponent via negative unsigned wrap-around
	assert(fixp_pow(f5, UINT32_MAX).val == INT64_MAX);
	fixp f_half = 0.5;
	assert(fixp_pow(f_half, -1) == 0);
	assert(fixp_sqrt(f5).toint() == 1);
	assert(fixp_sqrt(f5).tofloat() > 1.4f);
	assert(fixp_sqrt(f5).tofloat() < 1.5f);
	assert(fixp_sqrt(f10).tofloat() > 3.1f && fixp_sqrt(f10).tofloat() < 3.2f);
	double distf = sqrt(pow((a.min.x.todouble() - b.max.x.todouble()), 2) + pow((a.min.y.todouble() - a.max.y.todouble()), 2));
	fixp distp = fixp_distance(a.min, a.max);
	assert(distp >= distf - distf * 0.1f && distp <= distf + distf * 0.1f);
	double lenf = sqrt(dotf(a.max, a.max));
	fixp lenp = fixp_length(a.max);
	assert(lenp >= lenf - lenf * 0.01f && lenp <= lenf + lenf * 0.01f);
	double normf1  = a.max.x.todouble() / sqrt(dotf(a.max, a.max));
	double normf2  = a.max.y.todouble() / sqrt(dotf(a.max, a.max));
	ivec2 normp = fixp_normal(a.max);
	assert(normp.x == normf1);
	assert(normp.y == normf2);

	// Saturation tests
	{
		fixp sat = 1e30;
		assert(sat.val == INT64_MAX);
		fixp satn = -1e30;
		assert(satn.val == INT64_MIN);
	}
	{
		fixp amax;
		amax.val = INT64_MAX - 10;
		amax += fixp(1000);
		assert(amax.val == INT64_MAX);
		fixp amin;
		amin.val = INT64_MIN + 10;
		amin -= fixp(1000);
		assert(amin.val == INT64_MIN);
	}
	{
		fixp a;
		a.val = INT64_MAX / 2;
		a *= fixp(4);
		assert(a.val == INT64_MAX);
		fixp b;
		b.val = INT64_MAX;
		b /= fixp(0.5);
		assert(b.val == INT64_MAX);
	}

	// Constructors & unary negation
	{
		unsigned u_val = 123;
		uint64_t u64_val = 456;
		int64_t s64_val = 789;
		assert(fixp(u_val) == 123);
		assert(fixp(u64_val) == 456);
		assert(fixp(s64_val) == 789);
		assert(-f5 == -2);
		fixp minv;
		minv.val = INT64_MIN;
		assert((-minv).val == INT64_MAX);
	}

	// aabb::center()
	{
		aabb center_test_box = { { 10, 20 }, { 30, 40 } };
		ivec2 center_point = center_test_box.center();
		assert(center_point.x == 20);
		assert(center_point.y == 30);
	}

	// Edge cases & large multiplication
	{
		assert(fixp(1) / fixp(0) == 0);
		assert(fixp_intersect(fixp(1), fixp(1)) == 0);
		fixp large(100000);
		fixp large_sq = large * large;
		assert(large_sq.toint() == 10000000000LL);
		assert(fixp_sqrt(fixp(-1)) == 0);
		fixp tiny;
		tiny.val = 3;
		fixp tiny_sq = fixp_sqrt(tiny);
		assert((__int128)tiny_sq.val * tiny_sq.val <= ((__int128)tiny.val << fraction_bits));
		assert((__int128)(tiny_sq.val + 1) * (tiny_sq.val + 1) > ((__int128)tiny.val << fraction_bits));
		ivec2 zero_vec = { 0, 0 };
		assert(fixp_normal(zero_vec).x == 0 && fixp_normal(zero_vec).y == 0);
	}

	return 0;
}
