import std;
import synodic.instrumentation;

namespace instrumentation = peri::instrumentation;

struct NativeCollector
{
	std::vector<instrumentation::Event> events;
	std::vector<std::uint64_t> ended;
	bool failBegin = false;

	void Counter(const instrumentation::Event& event) { events.push_back(event); }
	void Gauge(const instrumentation::Event& event) { events.push_back(event); }
	void Histogram(const instrumentation::Event& event) { events.push_back(event); }
	void Log(const instrumentation::Event& event) { events.push_back(event); }
	void Marker(const instrumentation::Event& event) { events.push_back(event); }
	std::uint64_t Begin(const instrumentation::Event& event)
	{
		if (failBegin)
			throw std::runtime_error("scope start failed");
		events.push_back(event);
		return 17;
	}
	void End(std::uint64_t token) noexcept { ended.push_back(token); }
};

int main()
{
	auto collector = std::make_shared<NativeCollector>();
	std::weak_ptr<NativeCollector> weak = collector;
	instrumentation::Writer writer(collector);
	int payloads = 0;
	auto make = [&] {
		++payloads;
		return instrumentation::Event{.name = "native", .value = 1};
	};
	const auto line = std::source_location::current().line() + 1;
	writer.Counter(make);
	writer.Gauge(make);
	writer.Histogram(make);
	writer.Log(make);
	writer.Marker(make);
	{
		auto scope = writer.Scope(make);
		auto moved = std::move(scope);
		if constexpr (instrumentation::enabled)
			if (moved.Token() != 17)
				return 1;
	}
	if constexpr (instrumentation::enabled)
	{
		if (payloads != 6 || collector->events.size() != 6 || collector->ended != std::vector<std::uint64_t>{17})
			return 2;
		if (collector->events.front().signal != instrumentation::Signal::counter
			|| collector->events.front().location.line() != line
			|| collector->events.back().signal != instrumentation::Signal::scope)
			return 3;
		try
		{
			writer.Counter([] { return instrumentation::Event{.value = -1}; });
			return 4;
		}
		catch (const std::invalid_argument&) {}
		collector->failBegin = true;
		try
		{
			auto failed = writer.Scope(make);
			return 7;
		}
		catch (const std::runtime_error&) {}
		if (collector->ended.size() != 1)
			return 8;
	}
	else if (payloads != 0 || !collector->events.empty() || !collector->ended.empty())
		return 5;
	collector.reset();
	if (weak.expired() == instrumentation::enabled)
		return 6;

	auto temporary = std::make_shared<NativeCollector>();
	std::weak_ptr<NativeCollector> temporaryWeak = temporary;
	{
		auto scope = [&] {
			instrumentation::Writer temporaryWriter(temporary);
			return temporaryWriter.Scope([] { return instrumentation::Event{.name = "retained"}; });
		}();
		temporary.reset();
		if (temporaryWeak.expired() == instrumentation::enabled)
			return 9;
	}
	if (!temporaryWeak.expired())
		return 10;
}
