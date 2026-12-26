#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <type_traits>
#include <vector>

#if defined(__linux__) || defined(__unix__)
#include <time.h>
#endif

template <typename T>
inline void do_not_optimize(const T& val)
{
#if defined(__GNUC__) || defined(__clang__)
	asm volatile("" : : "r,m"(val) : "memory");
#else
	static volatile const void* sink;
	sink = &val;
#endif
}

template <typename T>
inline void do_not_optimize(T& val)
{
#if defined(__GNUC__) || defined(__clang__)
#if defined(__clang__)
	asm volatile("" : "+r,m"(val) : : "memory");
#else
	asm volatile("" : "+m,r"(val) : : "memory");
#endif
#else
	static volatile void* sink;
	sink = &val;
#endif
}

inline void clobber_memory()
{
#if defined(__GNUC__) || defined(__clang__)
	asm volatile("" : : : "memory");
#endif
}

struct perf_timer
{
	static inline uint64_t now_ns()
	{
#if defined(__linux__) || defined(__unix__)
		struct timespec t;
		clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
		return static_cast<uint64_t>(t.tv_sec) * 1000000000ull + static_cast<uint64_t>(t.tv_nsec);
#else
		return static_cast<uint64_t>(
			std::chrono::duration_cast<std::chrono::nanoseconds>(
				std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
	}

	uint64_t start = now_ns();

	inline void reset() { start = now_ns(); }

	inline uint64_t elapsed_ns() const { return now_ns() - start; }
};

inline void perf_report(const char* name, uint64_t iterations, uint64_t elapsed_ns)
{
	const double ms = static_cast<double>(elapsed_ns) / 1e6;
	const double ns_per_op = iterations ? static_cast<double>(elapsed_ns) / static_cast<double>(iterations) : 0.0;
	std::printf("%-30s %10.3f ms  %10.2f ns/op  (%llu iters)\n",
		name, ms, ns_per_op, static_cast<unsigned long long>(iterations));
}

template <typename Func>
inline void run_perf(const char* name, uint64_t iterations, Func&& fn)
{
	perf_timer timer;
	for (uint64_t i = 0; i < iterations; ++i)
	{
		if constexpr (std::is_invocable_v<Func&, uint64_t>)
		{
			fn(i);
		}
		else
		{
			fn();
		}
	}
	clobber_memory();
	perf_report(name, iterations, timer.elapsed_ns());
}

template <typename Func>
inline void run_perf_median(const char* name, uint64_t ops_per_sample, Func&& fn, int samples = 9, int warmup = 2)
{
	for (int w = 0; w < warmup; ++w)
	{
		fn();
		clobber_memory();
	}

	std::vector<uint64_t> times;
	times.reserve(samples);
	for (int s = 0; s < samples; ++s)
	{
		perf_timer timer;
		fn();
		clobber_memory();
		times.push_back(timer.elapsed_ns());
	}

	std::sort(times.begin(), times.end());
	const uint64_t median_ns = times[times.size() / 2];
	const uint64_t min_ns = times.front();
	const double median_ms = static_cast<double>(median_ns) / 1e6;
	const double median_ns_op = ops_per_sample ? static_cast<double>(median_ns) / static_cast<double>(ops_per_sample) : 0.0;
	const double min_ns_op = ops_per_sample ? static_cast<double>(min_ns) / static_cast<double>(ops_per_sample) : 0.0;
	std::printf("%-30s %10.3f ms  %10.2f ns/op (min %.2f, %d samples x %llu ops)\n",
		name, median_ms, median_ns_op, min_ns_op, samples, static_cast<unsigned long long>(ops_per_sample));
}
