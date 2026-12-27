import std;
import synodic.periapsis;
import synodic.instrumentation;

static_assert(peri::instrumentation::enabled == EXPECTED_INSTRUMENTATION);

struct Collector
{
	void Marker(const peri::instrumentation::Event&) { ++markers; }
	std::uint64_t Begin(const peri::instrumentation::Event&) { return 9; }
	void End(std::uint64_t token) noexcept { ended = token; }
	int markers = 0;
	std::uint64_t ended = 0;
};

int main()
{
	peri::InplaceString<16> value {std::string_view {"consumer"}};
	peri::instrumentation::Emit<peri::instrumentation::Signal::marker>(
		[] { return peri::instrumentation::Event{.name = "consumer"}; });
	auto collector = std::make_shared<Collector>();
	peri::instrumentation::Writer writer(collector);
	writer.Marker([] { return peri::instrumentation::Event{.name = "installed"}; });
	{
		auto scope = writer.Scope([] { return peri::instrumentation::Event{.name = "scope"}; });
	}
	if constexpr (peri::instrumentation::enabled)
		return value.size() == 8 && collector->markers == 1 && collector->ended == 9 ? 0 : 1;
	else
		return value.size() == 8 && collector->markers == 0 && collector->ended == 0 ? 0 : 1;
}
