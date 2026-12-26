#pragma once

// -- 2^10 fractional math --
// Floating point is notoriously non-deterministic when we want to be portable and can be slow, while numbers based around 100 (percentage) or any other
// 10-based value are not good for fast or accurate math. For this reason we here define a 2^10 system instead which we call "perten" values. Math using
// these values avoid most divisions and use less multiply instructions. These values are capped at their numerical maximum, and will never overflow or
// wrap around while using this API. The design is a bit clunky to make it so strongly typed that you cannot accidentally intermix it with other types
// of values. It is designed to easily and safely implement a multiplicative stats system.

// An "increase" approaches the type maximum, while a "reduce" approaches the base value ceiling. These can both be used on the same
// value if they are meant to be counteracting each other. Conversions between perten and percent are lossy: a percentage is quantized to the nearest
// 1/1024, so the error is at most half a LSB (~0.05%). Percent -> perten -> percent is stable for integers, while perten -> percent -> perten is not,
// as two nearby values may round to the same percent. Because the conversion rounds to nearest, complements are exact: full - p(x) == p(100 - x) for
// any integer percentage x. Be careful using percent as an intermediary for other math, as the error can cascade. For example adding a 10% value in
// perten and multiplying it by 10 will not yield you exactly 100%. We can safely operate on 0.1% precision and up to 4 million in total value, any
// precision beyond this point will be lost.

#include "dmath.h"
#include <array>
#include <assert.h>
#include <bit>

/// Ten bits precision
const int perten_bits = 10;

/// `perten_base` is equal to 1.0 or 100%
const uint32_t perten_base = (1 << perten_bits);

struct perten
{
	uint32_t value = 0;
	bool operator==(const perten& rhs) const { return value == rhs.value; }
	bool operator<=(const perten& rhs) const { return value <= rhs.value; }
	bool operator>=(const perten& rhs) const { return value >= rhs.value; }
	bool operator!=(const perten& rhs) const { return value != rhs.value; }
	bool operator>(const perten& rhs) const { return value > rhs.value; }
	bool operator<(const perten& rhs) const { return value < rhs.value; }
	perten operator+(const perten& rhs) const { return perten{(uint32_t)std::min<uint64_t>((uint64_t)value + rhs.value, UINT32_MAX)}; }
	perten operator-(const perten& rhs) const { return perten{(uint32_t)std::max<int64_t>((int64_t)value - rhs.value, 0)}; }
	void operator+=(const perten& rhs) { value = (uint32_t)std::min<uint64_t>((uint64_t)value + rhs.value, UINT32_MAX); }
	void operator-=(const perten& rhs) { value = (uint32_t)std::max<int64_t>((int64_t)value - rhs.value, 0); }
};

// Using these constants rather than converting from percentages preserves perfect accuracy
const perten perten_empty = perten{0};
const perten perten_full = perten{perten_base}; // 1024
const perten perten_half = perten{1 << (perten_bits - 1)}; // 512
const perten perten_quarter = perten{1 << (perten_bits - 2)}; // 256, or 25%
const perten perten_eight = perten{1 << (perten_bits - 3)}; // 128, close to 12%
const perten perten_16th = perten{1 << (perten_bits - 4)}; // 64, close to 6%
const perten perten_32th = perten{1 << (perten_bits - 5)}; // 32, close to 3%
const perten perten_64th = perten{1 << (perten_bits - 6)}; // 16, close to 1.6%
const perten perten_128th = perten{1 << (perten_bits - 7)}; // 8, close to 0.8%
const perten perten_256th = perten{1 << (perten_bits - 8)}; // 4, close to 0.4%
const perten perten_512th = perten{1 << (perten_bits - 9)}; // 2, close to 0.2%
const perten perten_1024th = perten{1 << (perten_bits - 10)}; // 1, close to 0.1%
const perten perten_double = perten{perten_base * 2};
const perten perten_triple = perten{perten_base * 3};
const perten perten_tenth = perten{102}; // but note how perten_tenth * 10 != perten_full
const perten perten_max = perten{UINT32_MAX};

/// Reduce `source` by `amount` and reduce `amount` by the amount actually reduced. Cannot reduce below zero.
static inline void perten_drain(perten& amount, perten& source) { const uint32_t old_amount = amount.value; amount.value -= std::min<uint32_t>(amount.value, source.value); source.value -= std::min<uint32_t>(old_amount, source.value); }
static inline __attribute__((const)) perten perten_multiply(perten a, perten b) { return perten{(uint32_t)((uint64_t)a.value * (uint64_t)b.value) >> perten_bits}; }
static inline __attribute__((const)) int perten_to_int(perten v) { return (int)(v.value >> perten_bits); }
static inline __attribute__((const)) unsigned perten_to_uint(perten v) { return (v.value >> perten_bits); }
static inline __attribute__((const)) double perten_to_float(perten v) { return ((double)v.value / (double)perten_base); }
static inline __attribute__((const)) int perten_to_percent(perten v) { return ((uint64_t)v.value * 100u + perten_base / 2) / perten_base; }
static inline __attribute__((const)) double perten_to_percentf(perten v) { return ceil((double)v.value * 1000.0f / (double)perten_base) / 10.0f; }
static inline __attribute__((const)) perten perten_from_percent(int v) { assert(v >= 0); if (v < 0) return perten_empty; return perten{(uint32_t)std::min<uint64_t>(((uint64_t)v * perten_base + 50u) / 100u, UINT32_MAX)}; }
static inline __attribute__((const)) perten perten_from_percent(uint32_t v) { return perten{(uint32_t)std::min<uint64_t>(((uint64_t)v * perten_base + 50u) / 100u, UINT32_MAX)}; }
static inline __attribute__((const)) perten perten_from_percent(double v) { assert(v >= 0.0); if (v < 0.0) return perten_empty; return perten{(uint32_t)std::min<double>(floor(v * (double)perten_base / 100.0 + 0.5), (double)UINT32_MAX)}; }
static inline __attribute__((const)) perten perten_from_uint(uint32_t v) { return perten{(uint32_t)std::min<uint64_t>((uint64_t)v << perten_bits, UINT32_MAX)}; }
static inline __attribute__((const)) perten perten_from_int(int v) { assert(v >= 0); return perten{(uint32_t)std::min<uint64_t>((uint64_t)v << perten_bits, UINT32_MAX)}; }
/// Multiplicatively increase a perten value by another perten value. It will not overflow.
static inline __attribute__((const)) perten perten_increase(perten orig, perten mod) { return perten{(uint32_t)std::min<uint64_t>(((uint64_t)orig.value * (mod.value + perten_base)) >> perten_bits, UINT32_MAX)}; }
/// Multiplicatively reduce a perten value by another perten value. It will approach but never reach the base value (ie 1.0 or 100%).
static inline __attribute__((const)) perten perten_reduce(perten orig, perten mod) { const uint32_t clamped = std::min<uint32_t>(mod.value, perten_base); return perten{((uint32_t)((uint64_t)orig.value * (perten_base - clamped)) >> perten_bits)}; }
/// Modify any value by a perten value.
static inline __attribute__((const)) perten perten_apply(perten orig, perten mod) { return perten{(uint32_t)std::min<uint64_t>(((uint64_t)orig.value * (uint64_t)mod.value) >> perten_bits, UINT32_MAX)}; }
/// Reverse a modification to any value by a perten value.
static inline __attribute__((const)) perten perten_apply_reverse(perten orig, perten mod) { if (mod.value == 0) return perten_max; return perten{(uint32_t)((uint64_t)orig.value << perten_bits) / mod.value}; }

// -- Lazy conditional perten multiplicative matrix
// This implements a simple cache for a matrix of values, where each column has a conditional and the only output is the cached product
// of the enabled column values for a given row.
template<size_t C, size_t R>
struct lazy_conditional_matrix
{
	static constexpr size_t col_words = (C + 63) / 64;
	static constexpr size_t row_words = (R + 63) / 64;

	lazy_conditional_matrix()
	{
		enabled_bits.fill(0);
		dirty.fill(0);
		cache.fill(perten_full);
		for (auto& col : col_nonfull) col.fill(0);
		for (auto& col : matrix) col.fill(perten_full);
	}

	/// return multiplicative product of all enabled columns
	inline perten row(int r)
	{
		if ((dirty[r >> 6] >> (r & 63)) & 1) calc(r);
		return cache[r];
	}

	/// modify one value and dirty its row if the column is enabled
	inline void modify(int c, int r, perten value)
	{
		matrix[c][r] = value;
		const size_t rw = static_cast<size_t>(r) >> 6;
		const uint64_t rbit = 1ULL << (r & 63);
		col_nonfull[c][rw] = (col_nonfull[c][rw] & ~rbit) | (static_cast<uint64_t>(value != perten_full) << (r & 63));
		if (is_enabled(c))
			dirty[rw] |= rbit;
	}

	/// modify one condition and dirty relevant rows
	inline void toggle(int c, bool v)
	{
		const size_t cw = static_cast<size_t>(c) >> 6;
		const uint64_t cbit = 1ULL << (c & 63);
		const bool cur = (enabled_bits[cw] & cbit) != 0;
		if (cur != v)
		{
			enabled_bits[cw] ^= cbit;
			for (size_t w = 0; w < row_words; ++w)
				dirty[w] |= col_nonfull[c][w];
		}
	}

	inline bool is_enabled(int c) const { return (enabled_bits[c >> 6] >> (c & 63)) & 1; }

private:
	void calc(int r)
	{
		perten acc = perten_full;
		for (size_t w = 0; w < col_words; ++w)
		{
			uint64_t mask = enabled_bits[w];
			while (mask)
			{
				const unsigned bit = static_cast<unsigned>(std::countr_zero(mask));
				acc = perten_multiply(acc, matrix[(w << 6) + bit][r]);
				mask &= mask - 1;
			}
		}
		cache[r] = acc;
		dirty[r >> 6] &= ~(1ULL << (r & 63));
	}

	std::array<std::array<perten, R>, C> matrix;
	std::array<std::array<uint64_t, row_words>, C> col_nonfull;
	std::array<uint64_t, col_words> enabled_bits;
	std::array<uint64_t, row_words> dirty;
	std::array<perten, R> cache;
};
