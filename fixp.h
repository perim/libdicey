#pragma once

// Fixed point high-performance fractional math. It is important that output remains deterministic
// and identical across different platforms. It is higher precision than perten.h which fills a
// bit of the same role but for math where the increased precision matters.

#include <algorithm>
#include <stdint.h>
#include <compare>

// -- Constants --

constexpr int64_t fraction_bits = 24;
constexpr int64_t integer_bits = 63 - fraction_bits;
constexpr int64_t fp_multiplier = 1LL << fraction_bits;

// -- Types --

// Signed bitshifts are implementation defined until c++20 but it works as c++20 everywhere we care about.
struct fixp
{
	static inline int64_t clamp_i64(__int128 v)
	{
		if (v > INT64_MAX) return INT64_MAX;
		if (v < INT64_MIN) return INT64_MIN;
		return (int64_t)v;
	}
	static inline int64_t clamp_fp(double v)
	{
		if (v != v) return 0;
		if (v >= 9223372036854775808.0) return INT64_MAX;
		if (v <= -9223372036854775808.0) return INT64_MIN;
		return (int64_t)v;
	}

	fixp(float x) : val(clamp_fp((double)x * (double)fp_multiplier)) {}
	fixp(double x) : val(clamp_fp(x * (double)fp_multiplier)) {}
	fixp(unsigned x) : val(clamp_i64((__int128)x << fraction_bits)) {}
	fixp(uint64_t x) : val(clamp_i64((__int128)x << fraction_bits)) {}
	fixp(int x) : val(clamp_i64((__int128)x << fraction_bits)) {}
	fixp(int64_t x) : val(clamp_i64((__int128)x << fraction_bits)) {}
	fixp(const fixp& x) : val(x.val) {}
	fixp() : val(0) {}

	inline float tofloat() const { return static_cast<float>(val) / fp_multiplier; }
	inline double todouble() const { return static_cast<double>(val) / fp_multiplier; }
	inline int64_t toint() const { return val >> fraction_bits; }

	inline fixp& operator+=(const fixp& rhs) { val = clamp_i64((__int128)val + rhs.val); return *this; }
	inline fixp& operator-=(const fixp& rhs) { val = clamp_i64((__int128)val - rhs.val); return *this; }
	inline fixp& operator*=(const fixp& rhs) { val = clamp_i64(((__int128)val * rhs.val) >> fraction_bits); return *this; }
	inline fixp& operator/=(const fixp& rhs)
	{
		if (rhs.val == 0) { val = 0; return *this; }
		val = clamp_i64(((__int128)val << fraction_bits) / rhs.val);
		return *this;
	}

	inline fixp operator-() const { fixp r; r.val = (val == INT64_MIN) ? INT64_MAX : -val; return r; }

	auto operator<=>(const fixp&) const = default;

	int64_t val;
};
inline fixp operator+(fixp lhs, const fixp& rhs) { lhs += rhs; return lhs; }
inline fixp operator-(fixp lhs, const fixp& rhs) { lhs -= rhs; return lhs; }
inline fixp operator*(fixp lhs, const fixp& rhs) { lhs *= rhs; return lhs; }
inline fixp operator/(fixp lhs, const fixp& rhs) { lhs /= rhs; return lhs; }

struct ivec2
{
	fixp x;
	fixp y;
};

struct aabb
{
	ivec2 min;
	ivec2 max;

	ivec2 center() const { return ivec2{ (min.x + max.x) * fixp(0.5), (min.y + max.y) * fixp(0.5) }; }
};

// -- Functions --

inline fixp fixp_sqrt(fixp x)
{
	if (x.val <= 0) return fixp();

	unsigned __int128 num = static_cast<unsigned __int128>(x.val) << fraction_bits;
	unsigned __int128 res = 0;
	unsigned __int128 bit = static_cast<unsigned __int128>(1) << 86;

	while (bit > num)
		bit >>= 2;

	while (bit != 0)
	{
		if (num >= res + bit)
		{
			num -= res + bit;
			res = (res >> 1) + bit;
		}
		else
		{
			res >>= 1;
		}
		bit >>= 2;
	}

	fixp r;
	r.val = static_cast<int64_t>(res);
	return r;
}
inline fixp fixp_pow(fixp base, unsigned exp) { fixp result = 1; for (;;) { if (exp & 1) result *= base; exp >>= 1; if (!exp) break; base *= base; } return result; }
inline fixp fixp_intersect(fixp da, fixp db) { fixp den = da - db; if (den.val == 0) return fixp(0); return da / den; }
inline fixp fixp_dot(ivec2 a, ivec2 b) { return a.x * b.x + a.y * b.y; }
inline fixp fixp_distance(ivec2 a, ivec2 b) { fixp dx = a.x - b.x; fixp dy = a.y - b.y; return fixp_sqrt(dx * dx + dy * dy); }
inline fixp fixp_length(ivec2 a) { return fixp_sqrt(fixp_dot(a, a)); }
inline ivec2 fixp_normal(ivec2 a) { const fixp len = fixp_length(a); if (len.val == 0) return ivec2{ fixp(0), fixp(0) }; return ivec2{ a.x / len, a.y / len }; }
inline bool fixp_overlaps(aabb a, aabb b) { int d0 = b.max.x < a.min.x; int d1 = a.max.x < b.min.x; int d2 = b.max.y < a.min.y; int d3 = a.max.y < b.min.y; return !(d0 | d1 | d2 | d3); }

// asin approximation via A&S 4.4.57 (Estrin form), valid for x in [-1, 1], max error ~7e-5
// Adapted from https://16bpp.net/blog/post/even-faster-asin-was-staring-right-at-me/
inline fixp fixp_asin(fixp x)
{
	constexpr int64_t c_halfpi = (int64_t)(1.5707963267948966 * fp_multiplier);
	constexpr int64_t c_a0 = (int64_t)(1.5707288 * fp_multiplier);
	constexpr int64_t c_a1 = (int64_t)(-0.2121144 * fp_multiplier);
	constexpr int64_t c_a2 = (int64_t)(0.0742610 * fp_multiplier);
	constexpr int64_t c_a3 = (int64_t)(-0.0187293 * fp_multiplier);

	fixp abs_x; abs_x.val = x.val < 0 ? -x.val : x.val;
	const fixp x2 = abs_x * abs_x;
	fixp a0; a0.val = c_a0; fixp a1; a1.val = c_a1; fixp a2; a2.val = c_a2; fixp a3; a3.val = c_a3;
	const fixp p = (a3 * abs_x + a2) * x2 + (a1 * abs_x + a0);
	fixp one_minus_x; one_minus_x.val = (int64_t)fp_multiplier - abs_x.val;
	const fixp x_diff = fixp_sqrt(one_minus_x);
	fixp result; result.val = c_halfpi - (x_diff * p).val;
	if (x.val < 0) result.val = -result.val;
	return result;
}
