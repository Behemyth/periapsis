import std;
import synodic.honesty.test;
import synodic.periapsis;

using namespace honesty::test;
using namespace honesty::test::literals;

namespace
{
	Suite SUITE(
		"utility",
		[]() -> Generator
		{
			co_yield "basic_hash_from_string"_test = [](const Requirements& requirements)
			{
				constexpr peri::Hash hash("root");
				static_assert(static_cast<std::uint32_t>(hash) == peri::FNV1a<std::uint32_t>::Hash("root"));
				static_assert(peri::Hash("root") != peri::Hash("child"));

				constexpr peri::Hash64 hash64("root");
				static_assert(static_cast<std::uint64_t>(hash64) == peri::FNV1a<std::uint64_t>::Hash("root"));

				std::string value("root");
				value.push_back('!');
				const peri::Hash runtimeHash(value);
				requirements.ExpectEquals(
					static_cast<std::uint32_t>(runtimeHash),
					peri::FNV1a<std::uint32_t>::Hash(value)
				);
				requirements.Expect(runtimeHash != peri::Hash("root"));
			};

			co_yield "exports_zstring_view"_test = [](const Requirements&)
			{
				constexpr std::zstring_view view("hello");
				static_assert(view.size() == 5);
			};

			co_yield "nth_element"_test = [](const Requirements&)
			{
				static_assert(1 == peri::nth_element<0>(1));
				static_assert(1 == peri::nth_element<0>(1, 2));
				static_assert(2 == peri::nth_element<1>(1, 2));
				static_assert(1 == peri::nth_element<0>(1, 2, 3));
				static_assert(2 == peri::nth_element<1>(1, 2, 3));
			};

			co_yield "exports_polyfills"_test = [](const Requirements& requirements)
			{
				std::inplace_vector<int, 2> vector;
				vector.push_back(1);
				auto lambda = [] { return 7; };
				std::function_ref<int()> ref(lambda);
				requirements.ExpectEquals(vector.size(), std::size_t{1});
				requirements.ExpectEquals(ref(), 7);
			};
		}
	);

	SuiteRegistrar _(SUITE);
}
