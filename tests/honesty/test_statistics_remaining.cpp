import std;
import synodic.honesty.test;
import synodic.periapsis;

using namespace honesty::test;
using namespace honesty::test::literals;
using namespace peri::statistics;

namespace
{
	template<std::floating_point T>
	bool ApproxEqual(T a, T b, T epsilon = T {0.0001})
	{
		return std::abs(a - b) < epsilon;
	}

	Suite STATISTICS_VARIANCE(
		"statistics_variance",
		[]() -> Generator
		{
			co_yield "empty_variance"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Variance> acc;
				static_assert(acc.Get<Variance>().Result() == 0.0);
			};
			co_yield "single_sample_variance"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Variance> acc;
					acc.Push(5.0);
					return acc.Get<Variance>().Result();
				}();
				static_assert(result == 0.0);  // Variance of single sample is 0
			};
			co_yield "two_samples_variance"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Variance> acc;
					acc.Push(2.0);
					acc.Push(4.0);
					return acc.Get<Variance>().Result();
				}();
				// Sample variance: sum((x - mean)^2) / (n-1)
				// Mean = 3, deviations = [-1, 1], sum of squares = 2, variance = 2/1 = 2
				static_assert(result == 2.0);
			};
			co_yield "population_variance"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Variance> acc;
					acc.Push(2.0);
					acc.Push(4.0);
					return acc.Get<Variance>().PopulationVariance();
				}();
				// Population variance: sum((x - mean)^2) / n = 2/2 = 1
				static_assert(result == 1.0);
			};
			co_yield "known_dataset"_test = [](const Requirements& requirements)
			{
				// Dataset: 2, 4, 4, 4, 5, 5, 7, 9
				// Mean = 5, Sample Variance = 4.571..., Population Variance = 4
				Accumulator<double, Variance> acc;
				acc.Push(2.0);
				acc.Push(4.0);
				acc.Push(4.0);
				acc.Push(4.0);
				acc.Push(5.0);
				acc.Push(5.0);
				acc.Push(7.0);
				acc.Push(9.0);

				requirements.Expect(ApproxEqual(acc.Get<Variance>().Mean(), 5.0));
				requirements.Expect(ApproxEqual(acc.Get<Variance>().PopulationVariance(), 4.0));
				requirements.Expect(ApproxEqual(acc.Get<Variance>().Result(), 32.0 / 7.0));	 // ~4.571
			};
			co_yield "std_dev"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Variance> acc;
				acc.Push(2.0);
				acc.Push(4.0);
				acc.Push(4.0);
				acc.Push(4.0);
				acc.Push(5.0);
				acc.Push(5.0);
				acc.Push(7.0);
				acc.Push(9.0);

				requirements.Expect(ApproxEqual(acc.Get<Variance>().PopulationStdDev(), 2.0));
			};
			co_yield "variance_tracks_mean"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Variance> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					return acc.Get<Variance>().Mean();
				}();
				static_assert(result == 2.0);
			};
		}
	);

	Suite STATISTICS_COMPOSITE(
		"statistics_composite",
		[]() -> Generator
		{
			co_yield "basic_stats"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Count, Sum, Mean, Min, Max> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					acc.Push(4.0);
					acc.Push(5.0);
					return std::tuple {
						acc.Get<Count>().Result(),
						acc.Get<Sum>().Result(),
						acc.Get<Mean>().Result(),
						*acc.Get<Min>().Result(),
						*acc.Get<Max>().Result()};
				}();
				static_assert(std::get<0>(result) == 5);
				static_assert(std::get<1>(result) == 15.0);
				static_assert(std::get<2>(result) == 3.0);
				static_assert(std::get<3>(result) == 1.0);
				static_assert(std::get<4>(result) == 5.0);
			};
			co_yield "has_feature"_test = [](const Requirements&)
			{
				using Stats = Accumulator<double, Count, Mean>;
				static_assert(Stats::Has<Count>());
				static_assert(Stats::Has<Mean>());
				static_assert(!Stats::Has<Variance>());
				static_assert(!Stats::Has<Sum>());
			};
			co_yield "basic_stats_alias"_test = [](const Requirements& requirements)
			{
				BasicStats<double> stats;
				stats.Push(1.0);
				stats.Push(2.0);
				stats.Push(3.0);

				requirements.ExpectEquals(stats.Get<Count>().Result(), 3);
				requirements.Expect(ApproxEqual(stats.Get<Mean>().Result(), 2.0));
			};
		}
	);

	Suite STATISTICS_WEIGHTED(
		"statistics_weighted",
		[]() -> Generator
		{
			co_yield "weighted_sum"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Sum> acc;
				acc.Push(2.0, 3.0);	 // value=2, weight=3 -> contributes 6
				acc.Push(4.0, 2.0);	 // value=4, weight=2 -> contributes 8

				requirements.Expect(ApproxEqual(acc.Get<Sum>().Result(), 14.0));
			};
			co_yield "weighted_mean"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Mean> acc;
				// Weighted mean of (1, weight=2) and (3, weight=2) should be 2
				acc.Push(1.0, 2.0);
				acc.Push(3.0, 2.0);

				requirements.Expect(ApproxEqual(acc.Get<Mean>().Result(), 2.0));
			};
			co_yield "mixed_weighted_unweighted"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Count> acc;
				acc.Push(1.0);		 // unweighted
				acc.Push(2.0, 2.0);	 // weighted

				requirements.ExpectEquals(acc.Get<Count>().Result(), 2);
			};
		}
	);

	Suite STATISTICS_ROLLING(
		"statistics_rolling",
		[]() -> Generator
		{
			co_yield "rolling_mean_partial_window"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, RollingMean<5>> acc;
					acc.Push(2.0);
					acc.Push(4.0);
					return acc.Get<RollingMean<5>>().Result();
				}();
				static_assert(result == 3.0);  // (2 + 4) / 2
			};
			co_yield "rolling_mean_full_window"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, RollingMean<3>> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					acc.Push(4.0);	// Pushes out 1.0
					acc.Push(5.0);	// Pushes out 2.0
					return acc.Get<RollingMean<3>>().Result();
				}();
				// Window contains [3, 4, 5], mean = 4
				static_assert(result == 4.0);
			};
			co_yield "window_full_check"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, RollingMean<3>> acc;
					bool before_full = acc.Get<RollingMean<3>>().WindowFull();
					acc.Push(1.0);
					acc.Push(2.0);
					bool still_not_full = acc.Get<RollingMean<3>>().WindowFull();
					acc.Push(3.0);
					bool now_full = acc.Get<RollingMean<3>>().WindowFull();
					return std::tuple {before_full, still_not_full, now_full};
				}();
				static_assert(!std::get<0>(result));
				static_assert(!std::get<1>(result));
				static_assert(std::get<2>(result));
			};
			co_yield "rolling_variance"_test = [](const Requirements& requirements)
			{
				Accumulator<double, RollingVariance<4>> acc;
				acc.Push(2.0);
				acc.Push(4.0);
				acc.Push(4.0);
				acc.Push(4.0);

				// Window: [2, 4, 4, 4], mean = 3.5
				// Population variance = ((2-3.5)² + (4-3.5)² + (4-3.5)² + (4-3.5)²)/4 = 0.75
				// Sample variance = 0.75 * 4/3 = 1.0
				requirements.Expect(ApproxEqual(acc.Get<RollingVariance<4>>().Result(), 1.0, 0.1));
			};
		}
	);

	Suite STATISTICS_QUERY(
		"statistics_query",
		[]() -> Generator
		{
			co_yield "extract_functions"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Count, Sum, Mean, Variance, Min, Max> acc;
				acc.Push(1.0);
				acc.Push(2.0);
				acc.Push(3.0);

				requirements.ExpectEquals(ExtractCount(acc), 3);
				requirements.Expect(ApproxEqual(ExtractSum(acc), 6.0));
				requirements.Expect(ApproxEqual(ExtractMean(acc), 2.0));
				requirements.Expect(ApproxEqual(ExtractVariance(acc), 1.0));
				requirements.Expect(ExtractMin(acc).has_value());
				requirements.ExpectEquals(*ExtractMin(acc), 1.0);
				requirements.ExpectEquals(*ExtractMax(acc), 3.0);
			};
			co_yield "std_dev_extract"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Variance> acc;
				acc.Push(2.0);
				acc.Push(4.0);

				// Sample stdDev of [2, 4] = sqrt(2) ≈ 1.414
				requirements.Expect(ApproxEqual(ExtractStdDev(acc), std::sqrt(2.0)));
			};
			co_yield "range_function"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Min, Max> acc;
				acc.Push(5.0);
				acc.Push(2.0);
				acc.Push(8.0);

				auto r = Range(acc);
				requirements.Expect(r.has_value());
				requirements.Expect(ApproxEqual(*r, 6.0));	// 8 - 2
			};
			co_yield "coefficient_of_variation"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Variance> acc;
				acc.Push(10.0);
				acc.Push(20.0);
				acc.Push(30.0);

				// Mean = 20, stdDev ≈ 10, CV = 10/20 = 0.5
				auto cv = CoefficientOfVariation(acc);
				requirements.Expect(ApproxEqual(cv, 0.5));
			};
		}
	);

	Suite STATISTICS_RESET(
		"statistics_reset",
		[]() -> Generator
		{
			co_yield "reset_all_features"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Count, Sum, Mean, Min, Max> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					acc.Reset();

					return std::tuple {
						acc.Get<Count>().Result(),
						acc.Get<Sum>().Result(),
						acc.Get<Mean>().Result(),
						acc.Get<Min>().Result().has_value(),
						acc.Get<Max>().Result().has_value()};
				}();

				static_assert(std::get<0>(result) == 0);
				static_assert(std::get<1>(result) == 0.0);
				static_assert(std::get<2>(result) == 0.0);
				static_assert(!std::get<3>(result));
				static_assert(!std::get<4>(result));
			};
			co_yield "accumulate_after_reset"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Mean> acc;
					acc.Push(10.0);
					acc.Push(20.0);
					acc.Reset();
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					return acc.Get<Mean>().Result();
				}();
				static_assert(result == 2.0);
			};
		}
	);

	Suite STATISTICS_MOMENT(
		"statistics_moment",
		[]() -> Generator
		{
			co_yield "first_moment_equals_mean"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Moment<1>, Mean> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					return std::pair {acc.Get<Moment<1>>().Result(), acc.Get<Mean>().Result()};
				}();
				static_assert(result.first == result.second);
			};
			co_yield "second_moment"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Moment<2>> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					return acc.Get<Moment<2>>().Result();
				}();
				// E[X²] = (1 + 4 + 9) / 3 = 14/3 ≈ 4.667
				static_assert(result == 14.0 / 3.0);
			};
		}
	);

	Suite STATISTICS_PERCENTILE(
		"statistics_percentile",
		[]() -> Generator
		{
			co_yield "empty_percentile"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Percentile<50>> acc;
				static_assert(acc.Get<Percentile<50>>().Result() == 0.0);
			};
			co_yield "single_sample"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Percentile<50>> acc;
					acc.Push(5.0);
					return acc.Get<Percentile<50>>().Result();
				}();
				static_assert(result == 5.0);
			};
			co_yield "two_samples"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Percentile<50>> acc;
				acc.Push(2.0);
				acc.Push(8.0);
				const auto result = acc.Get<Percentile<50>>().Result();
				// Median of [2, 8] should be around 5.0 (P² is an approximation)
				requirements.Expect(ApproxEqual(result, 5.0, 0.5));
			};
			co_yield "five_samples_median"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Percentile<50>> acc;
				acc.Push(1.0);
				acc.Push(2.0);
				acc.Push(3.0);
				acc.Push(4.0);
				acc.Push(5.0);
				const auto result = acc.Get<Percentile<50>>().Result();
				// Median of [1,2,3,4,5] should be around 3.0 (P² is an approximation)
				requirements.Expect(ApproxEqual(result, 3.0, 0.5));
			};
			co_yield "median_alias"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Median> acc;
				acc.Push(1.0);
				acc.Push(2.0);
				acc.Push(3.0);
				acc.Push(4.0);
				acc.Push(5.0);
				const auto result = acc.Get<Median>().Result();
				// Median of [1,2,3,4,5] should be around 3.0 (P² is an approximation)
				requirements.Expect(ApproxEqual(result, 3.0, 0.5));
			};
			co_yield "larger_dataset"_test = [](const Requirements& requirements)
			{
				// Test P² algorithm with more data points
				Accumulator<double, Percentile<50>> acc;

				// Push values 1-100
				for (int i = 1; i <= 100; ++i)
				{
					acc.Push(static_cast<double>(i));
				}

				// Median should be approximately 50.5
				const auto result = acc.Get<Percentile<50>>().Result();
				requirements.Expect(ApproxEqual(result, 50.5, 1.0));  // Allow some error due to approximation
			};
			co_yield "percentile25"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Percentile<25>> acc;

				// Push values 1-100
				for (int i = 1; i <= 100; ++i)
				{
					acc.Push(static_cast<double>(i));
				}

				// 25th percentile should be approximately 25.75
				const auto result = acc.Get<Percentile<25>>().Result();
				requirements.Expect(ApproxEqual(result, 25.75, 2.0));  // P² has some approximation error
			};
			co_yield "percentile75"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Percentile<75>> acc;

				// Push values 1-100
				for (int i = 1; i <= 100; ++i)
				{
					acc.Push(static_cast<double>(i));
				}

				// 75th percentile should be approximately 75.25
				const auto result = acc.Get<Percentile<75>>().Result();
				requirements.Expect(ApproxEqual(result, 75.25, 2.0));
			};
			co_yield "percentile0"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Percentile<0>> acc;

				acc.Push(5.0);
				acc.Push(10.0);
				acc.Push(15.0);
				acc.Push(20.0);
				acc.Push(25.0);

				// 0th percentile is the minimum
				const auto result = acc.Get<Percentile<0>>().Result();
				requirements.Expect(ApproxEqual(result, 5.0, 0.1));
			};
			co_yield "percentile100"_test = [](const Requirements& requirements)
			{
				Accumulator<double, Percentile<100>> acc;

				acc.Push(5.0);
				acc.Push(10.0);
				acc.Push(15.0);
				acc.Push(20.0);
				acc.Push(25.0);

				// 100th percentile is the maximum
				const auto result = acc.Get<Percentile<100>>().Result();
				requirements.Expect(ApproxEqual(result, 25.0, 0.1));
			};
			co_yield "gaussian_distribution"_test = [](const Requirements& requirements)
			{
				// Approximate test with samples that should give predictable percentiles
				// Using a simple deterministic sequence that mimics sorted data
				Accumulator<double, Percentile<10>, Percentile<50>, Percentile<90>> acc;

				// Push 1000 values: 0.001, 0.002, ..., 1.0
				for (int i = 1; i <= 1000; ++i)
				{
					acc.Push(static_cast<double>(i) / 1000.0);
				}

				const auto p10 = acc.Get<Percentile<10>>().Result();
				const auto p50 = acc.Get<Percentile<50>>().Result();
				const auto p90 = acc.Get<Percentile<90>>().Result();

				// P10 should be around 0.1, P50 around 0.5, P90 around 0.9
				requirements.Expect(ApproxEqual(p10, 0.1, 0.02));
				requirements.Expect(ApproxEqual(p50, 0.5, 0.02));
				requirements.Expect(ApproxEqual(p90, 0.9, 0.02));
			};
			co_yield "median_stats_alias"_test = [](const Requirements& requirements)
			{
				MedianStats<double> stats;
				stats.Push(1.0);
				stats.Push(2.0);
				stats.Push(3.0);
				stats.Push(4.0);
				stats.Push(5.0);

				requirements.ExpectEquals(stats.Get<Count>().Result(), 5);
				requirements.Expect(ApproxEqual(stats.Get<Mean>().Result(), 3.0));
				requirements.Expect(ApproxEqual(stats.Get<Median>().Result(), 3.0));
			};
			co_yield "quartile_stats_alias"_test = [](const Requirements& requirements)
			{
				QuartileStats<double> stats;

				// Push values 1-100
				for (int i = 1; i <= 100; ++i)
				{
					stats.Push(static_cast<double>(i));
				}

				requirements.ExpectEquals(stats.Get<Count>().Result(), 100);
				requirements.ExpectEquals(*stats.Get<Min>().Result(), 1.0);
				requirements.ExpectEquals(*stats.Get<Max>().Result(), 100.0);

				// Quartiles (with P² approximation tolerance)
				requirements.Expect(ApproxEqual(stats.Get<Percentile<25>>().Result(), 25.75, 2.0));
				requirements.Expect(ApproxEqual(stats.Get<Percentile<50>>().Result(), 50.5, 1.0));
				requirements.Expect(ApproxEqual(stats.Get<Percentile<75>>().Result(), 75.25, 2.0));
			};
			co_yield "reversed_input"_test = [](const Requirements& requirements)
			{
				// Test with data arriving in reverse order (worst case for some algorithms)
				Accumulator<double, Percentile<50>> acc;

				for (int i = 100; i >= 1; --i)
				{
					acc.Push(static_cast<double>(i));
				}

				const auto result = acc.Get<Percentile<50>>().Result();
				requirements.Expect(ApproxEqual(result, 50.5, 1.5));
			};
			co_yield "constant_values"_test = [](const Requirements& requirements)
			{
				// All same values
				Accumulator<double, Percentile<50>> acc;
				for (int i = 0; i < 10; ++i)
				{
					acc.Push(42.0);
				}
				const auto result = acc.Get<Percentile<50>>().Result();
				requirements.Expect(ApproxEqual(result, 42.0, 0.1));
			};
		}
	);

	SuiteRegistrar statistics_varianceRegistrar(STATISTICS_VARIANCE);
	SuiteRegistrar statistics_compositeRegistrar(STATISTICS_COMPOSITE);
	SuiteRegistrar statistics_weightedRegistrar(STATISTICS_WEIGHTED);
	SuiteRegistrar statistics_rollingRegistrar(STATISTICS_ROLLING);
	SuiteRegistrar statistics_queryRegistrar(STATISTICS_QUERY);
	SuiteRegistrar statistics_resetRegistrar(STATISTICS_RESET);
	SuiteRegistrar statistics_momentRegistrar(STATISTICS_MOMENT);
	SuiteRegistrar statistics_percentileRegistrar(STATISTICS_PERCENTILE);
}
