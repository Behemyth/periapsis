import std;
import synodic.honesty.test;
import synodic.periapsis;

using namespace honesty::test;
using namespace honesty::test::literals;
using namespace peri::statistics;

namespace
{
	Suite COUNT(
		"statistics_count",
		[]() -> Generator
		{
			co_yield "empty_count"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Count> acc;
				static_assert(acc.Get<Count>().Result() == 0);
			};
			co_yield "single_sample"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Count> acc;
					acc.Push(1.0);
					return acc.Get<Count>().Result();
				}();
				static_assert(result == 1);
			};
			co_yield "multiple_samples"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Count> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					return acc.Get<Count>().Result();
				}();
				static_assert(result == 3);
			};
			co_yield "reset"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Count> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Reset();
					return acc.Get<Count>().Result();
				}();
				static_assert(result == 0);
			};
		}
	);

	Suite SUM(
		"statistics_sum",
		[]() -> Generator
		{
			co_yield "empty_sum"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Sum> acc;
				static_assert(acc.Get<Sum>().Result() == 0.0);
			};
			co_yield "single_sample"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Sum> acc;
					acc.Push(5.0);
					return acc.Get<Sum>().Result();
				}();
				static_assert(result == 5.0);
			};
			co_yield "multiple_samples"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Sum> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					return acc.Get<Sum>().Result();
				}();
				static_assert(result == 6.0);
			};
			co_yield "integer_samples"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<int, Sum> acc;
					acc.Push(10);
					acc.Push(20);
					acc.Push(30);
					return acc.Get<Sum>().Result();
				}();
				static_assert(result == 60.0);
			};
		}
	);

	Suite MIN_MAX(
		"statistics_min_max",
		[]() -> Generator
		{
			co_yield "empty_min"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Min> acc;
				static_assert(!acc.Get<Min>().Result().has_value());
			};
			co_yield "empty_max"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Max> acc;
				static_assert(!acc.Get<Max>().Result().has_value());
			};
			co_yield "single_sample_min"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Min> acc;
					acc.Push(5.0);
					return acc.Get<Min>().Result();
				}();
				static_assert(result.has_value());
				static_assert(*result == 5.0);
			};
			co_yield "multiple_samples_min"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Min> acc;
					acc.Push(3.0);
					acc.Push(1.0);
					acc.Push(4.0);
					acc.Push(1.5);
					return acc.Get<Min>().Result();
				}();
				static_assert(*result == 1.0);
			};
			co_yield "multiple_samples_max"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Max> acc;
					acc.Push(3.0);
					acc.Push(1.0);
					acc.Push(4.0);
					acc.Push(1.5);
					return acc.Get<Max>().Result();
				}();
				static_assert(*result == 4.0);
			};
			co_yield "min_max_combined"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Min, Max> acc;
					acc.Push(5.0);
					acc.Push(2.0);
					acc.Push(8.0);
					acc.Push(1.0);
					return std::pair {*acc.Get<Min>().Result(), *acc.Get<Max>().Result()};
				}();
				static_assert(result.first == 1.0);
				static_assert(result.second == 8.0);
			};
			co_yield "result_or_default"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Min> acc;
				static_assert(acc.Get<Min>().ResultOr(-1.0) == -1.0);
			};
		}
	);

	Suite MEAN(
		"statistics_mean",
		[]() -> Generator
		{
			co_yield "empty_mean"_test = [](const Requirements&)
			{
				constexpr Accumulator<double, Mean> acc;
				static_assert(acc.Get<Mean>().Result() == 0.0);
			};
			co_yield "single_sample"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Mean> acc;
					acc.Push(5.0);
					return acc.Get<Mean>().Result();
				}();
				static_assert(result == 5.0);
			};
			co_yield "two_samples"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Mean> acc;
					acc.Push(2.0);
					acc.Push(4.0);
					return acc.Get<Mean>().Result();
				}();
				static_assert(result == 3.0);
			};
			co_yield "multiple_samples"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<double, Mean> acc;
					acc.Push(1.0);
					acc.Push(2.0);
					acc.Push(3.0);
					acc.Push(4.0);
					acc.Push(5.0);
					return acc.Get<Mean>().Result();
				}();
				static_assert(result == 3.0);
			};
			co_yield "integer_samples"_test = [](const Requirements&)
			{
				constexpr auto result = []
				{
					Accumulator<int, Mean> acc;
					acc.Push(2);
					acc.Push(4);
					acc.Push(6);
					return acc.Get<Mean>().Result();
				}();
				static_assert(result == 4.0);
			};
		}
	);

	SuiteRegistrar countRegistrar(COUNT);
	SuiteRegistrar sumRegistrar(SUM);
	SuiteRegistrar minMaxRegistrar(MIN_MAX);
	SuiteRegistrar meanRegistrar(MEAN);
}
