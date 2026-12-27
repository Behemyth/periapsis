import std;
import synodic.honesty.test;
import synodic.periapsis;

using namespace honesty::test;
using namespace honesty::test::literals;

namespace
{
	int Twice(int value)
	{
		return value * 2;
	}

	Suite ZSTRING_VIEW(
		"zstring_view",
		[]() -> Generator
		{
			co_yield "preserves_null_termination"_test = [](const Requirements& requirements)
			{
				constexpr std::zstring_view view("hello");
				static_assert(view.size() == 5);
				static_assert(view.c_str()[view.size()] == '\0');
				requirements.ExpectEquals(std::string_view(view), std::string_view{"hello"});
			};
			co_yield "remove_prefix_preserves_terminator"_test = [](const Requirements& requirements)
			{
				std::zstring_view view("hello");
				view.remove_prefix(2);
				requirements.ExpectEquals(std::string_view(view), std::string_view{"llo"});
				requirements.ExpectEquals(view.c_str()[view.size()], '\0');
			};
		}
	);

	Suite FUNCTION_REF(
		"function_ref",
		[]() -> Generator
		{
			co_yield "invokes_lambda"_test = [](const Requirements& requirements)
			{
				int calls = 0;
				auto lambda = [&](int value) {
					++calls;
					return value + 1;
				};
				std::function_ref<int(int)> ref(lambda);
				requirements.ExpectEquals(ref(1), 2);
				requirements.ExpectEquals(calls, 1);
			};
			co_yield "invokes_free_function"_test = [](const Requirements& requirements)
			{
				std::function_ref<int(int)> ref(Twice);
				requirements.ExpectEquals(ref(4), 8);
			};
			co_yield "invokes_nontype_bound_member"_test = [](const Requirements& requirements)
			{
				struct Counter
				{
					int value = 0;

					void Add(int amount)
					{
						value += amount;
					}
				};
				Counter counter;
				std::function_ref<void(int)> ref(std::nontype<&Counter::Add>, counter);
				ref(3);
				requirements.ExpectEquals(counter.value, 3);
			};
		}
	);

	Suite INPLACE_VECTOR(
		"inplace_vector",
		[]() -> Generator
		{
			co_yield "push_back_within_capacity"_test = [](const Requirements& requirements)
			{
				std::inplace_vector<int, 4> vector;
				vector.push_back(1);
				vector.push_back(2);
				requirements.ExpectEquals(vector.size(), std::size_t{2});
				requirements.ExpectEquals(vector.capacity(), std::size_t{4});
				requirements.ExpectEquals(vector[0], 1);
				requirements.ExpectEquals(vector[1], 2);
			};
			co_yield "try_push_back_fails_when_full"_test = [](const Requirements& requirements)
			{
				std::inplace_vector<int, 1> vector;
				requirements.Expect(vector.try_push_back(1) != nullptr);
				requirements.Expect(vector.try_push_back(2) == nullptr);
				requirements.ExpectEquals(vector.size(), std::size_t{1});
			};
			co_yield "constinit_storage"_test = [](const Requirements& requirements)
			{
				constinit static std::inplace_vector<int*, 2> registry;
				static int value = 0;
				registry.push_back(&value);
				requirements.ExpectEquals(registry.size(), std::size_t{1});
				registry.clear();
			};
		}
	);

	Suite INPLACE_STRING(
		"inplace_string",
		[]() -> Generator
		{
			co_yield "from_literal"_test = [](const Requirements& requirements)
			{
				constexpr peri::InplaceString<16> string = "periapsis";
				requirements.ExpectEquals(string.view(), std::string_view{"periapsis"});
			};
			co_yield "from_string_view"_test = [](const Requirements& requirements)
			{
				const std::string_view source = "orbit";
				peri::InplaceString<8> string(source);
				requirements.ExpectEquals(string.size(), source.size());
				requirements.ExpectEquals(string.view(), source);
				requirements.ExpectEquals(string.c_str()[source.size()], '\0');
			};
			co_yield "from_string_view_at_capacity"_test = [](const Requirements& requirements)
			{
				const std::string_view source = "12345678";
				peri::InplaceString<8> string(source);
				requirements.ExpectEquals(string.size(), std::size_t{8});
				requirements.ExpectEquals(string.view(), source);
			};
			co_yield "empty"_test = [](const Requirements& requirements)
			{
				peri::InplaceString<4> string;
				requirements.ExpectEquals(string.size(), std::size_t{0});
				requirements.Expect(string.view().empty());
			};
		}
	);

	Suite TYPE_TRAITS(
		"type_traits",
		[]() -> Generator
		{
			co_yield "minimal_unsigned_type_boundaries"_test = [](const Requirements&)
			{
				static_assert(std::is_same_v<peri::MinimalUnsignedType<0>, std::uint8_t>);
				static_assert(std::is_same_v<peri::MinimalUnsignedType<std::numeric_limits<std::uint8_t>::max()>, std::uint8_t>);
				static_assert(std::is_same_v<peri::MinimalUnsignedType<std::numeric_limits<std::uint8_t>::max() + 1>, std::uint16_t>);
				static_assert(std::is_same_v<peri::MinimalUnsignedType<std::numeric_limits<std::uint16_t>::max()>, std::uint16_t>);
				static_assert(std::is_same_v<peri::MinimalUnsignedType<std::numeric_limits<std::uint16_t>::max() + 1>, std::uint32_t>);
				static_assert(std::is_same_v<peri::MinimalUnsignedType<std::numeric_limits<std::uint32_t>::max()>, std::uint32_t>);
				static_assert(std::is_same_v<peri::MinimalUnsignedType<std::numeric_limits<std::uint32_t>::max() + 1ULL>, std::uint64_t>);
			};
			co_yield "minimal_signed_type_boundaries"_test = [](const Requirements&)
			{
				static_assert(std::is_same_v<peri::MinimalSignedType<0>, std::int8_t>);
				static_assert(std::is_same_v<peri::MinimalSignedType<std::numeric_limits<std::int8_t>::max()>, std::int8_t>);
				static_assert(std::is_same_v<peri::MinimalSignedType<std::numeric_limits<std::int8_t>::max() + 1>, std::int16_t>);
				static_assert(std::is_same_v<peri::MinimalSignedType<std::numeric_limits<std::int16_t>::max()>, std::int16_t>);
				static_assert(std::is_same_v<peri::MinimalSignedType<std::numeric_limits<std::int16_t>::max() + 1>, std::int32_t>);
				static_assert(std::is_same_v<peri::MinimalSignedType<std::numeric_limits<std::int32_t>::max()>, std::int32_t>);
				static_assert(std::is_same_v<peri::MinimalSignedType<std::numeric_limits<std::int32_t>::max() + 1ULL>, std::int64_t>);
			};
			co_yield "minimal_integer_type_backward_compatibility"_test = [](const Requirements&)
			{
				static_assert(std::is_same_v<peri::MinimalIntegerType<0>, peri::MinimalUnsignedType<0>>);
				static_assert(std::is_same_v<peri::MinimalIntegerType<256>, peri::MinimalUnsignedType<256>>);
			};
		}
	);

	SuiteRegistrar typeTraitsRegistrar(TYPE_TRAITS);
	SuiteRegistrar zstringViewRegistrar(ZSTRING_VIEW);
	SuiteRegistrar functionRefRegistrar(FUNCTION_REF);
	SuiteRegistrar inplaceVectorRegistrar(INPLACE_VECTOR);
	SuiteRegistrar inplaceStringRegistrar(INPLACE_STRING);
}
