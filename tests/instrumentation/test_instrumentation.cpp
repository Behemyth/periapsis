import std;
import synodic.instrumentation;
import synodic.periapsis;

namespace instrumentation = peri::instrumentation;

class Recorder final : public instrumentation::Backend
{
public:
	void Record(const instrumentation::Event& event) noexcept override
	{
		std::lock_guard lock(mutex);
		signals.push_back(event.signal);
		values.push_back(event.value);
		events.push_back(event);
	}

	std::uint64_t Begin(const instrumentation::Event& event) noexcept override
	{
		std::lock_guard lock(mutex);
		signals.push_back(event.signal);
		events.push_back(event);
		return ++next;
	}

	void End(std::uint64_t token) noexcept override
	{
		std::lock_guard lock(mutex);
		ends.push_back(token);
	}

	std::mutex mutex;
	std::vector<instrumentation::Signal> signals;
	std::vector<double> values;
	std::vector<instrumentation::Event> events;
	std::vector<std::uint64_t> ends;
	std::uint64_t next = 0;
};

class FailingBackend final : public instrumentation::Backend
{
public:
	void Record(const instrumentation::Event&) override
	{
		throw std::runtime_error("record");
	}

	std::uint64_t Begin(const instrumentation::Event&) override
	{
		throw std::runtime_error("begin");
	}

	void End(std::uint64_t) noexcept override
	{
		++ends;
	}

	int ends = 0;
};

class ReentrantBackend final : public instrumentation::Backend
{
public:
	void Record(const instrumentation::Event&) override
	{
		instrumentation::SetDefault([] { return instrumentation::Handle{}; });
		for (int index = 0; index != 128; ++index)
		{
			values.push_back(std::make_unique<peri::ThreadLocal<int>>());
			(void)values.back()->Get();
		}
	}

	std::uint64_t Begin(const instrumentation::Event&) override { return 0; }
	void End(std::uint64_t) noexcept override {}

	std::vector<std::unique_ptr<peri::ThreadLocal<int>>> values;
};

int main()
{
	auto recorder = std::make_shared<Recorder>();
	int payloads = 0;
	int handles = 0;
	instrumentation::SetDefault([&] { ++handles; return recorder; });
	auto event = [&] {
		++payloads;
		return instrumentation::Event{.name = "event", .value = 1};
	};
	auto log_line = std::source_location::current().line() + 1;
	instrumentation::Emit<instrumentation::Signal::log>([&] {
		++payloads;
		auto log = instrumentation::FormattedLog("test", instrumentation::Level::warning, "value {}", 42);
		log.attributes.push_back({"key", std::string("value")});
		return log;
	});
	instrumentation::Emit<instrumentation::Signal::marker>(event);
	instrumentation::Emit<instrumentation::Signal::counter>(event);
	instrumentation::Emit<instrumentation::Signal::gauge>(event);
	instrumentation::Emit<instrumentation::Signal::histogram>(event);
	instrumentation::EmitWith<instrumentation::Signal::marker>(
		[&] { ++handles; return recorder; }, event);
	{
		auto outer = instrumentation::MakeScope(event);
		auto inner = instrumentation::MakeScopeWith([&] { ++handles; return recorder; }, [&] {
			auto child = event();
			child.parent_scope = outer.Token();
			return child;
		});
		auto moved = std::move(inner);
	}
	instrumentation::SetDefault([] { return instrumentation::Handle{}; });
	instrumentation::Emit<instrumentation::Signal::log>(event);

	if constexpr (instrumentation::enabled)
	{
		if (payloads != 8 || handles != 3 || recorder->signals.size() != 8)
			return 1;
		if (recorder->ends != std::vector<std::uint64_t>{2, 1})
			return 2;
		if (recorder->events[0].message != "value 42"
			|| recorder->events[0].location.line() != log_line
			|| std::get<std::string>(recorder->events[0].attributes[0].value) != "value"
			|| recorder->events.back().parent_scope != 1)
			return 5;
		try
		{
			instrumentation::EmitWith<instrumentation::Signal::counter>(
				[&] { return recorder; },
				[] { return instrumentation::Event{.value = -1}; });
			return 3;
		}
		catch (const std::invalid_argument&)
		{
		}
		const auto ended = recorder->ends.size();
		auto return_early = [&] {
			auto scope = instrumentation::MakeScopeWith(
				[&] { return recorder; },
				[] { return instrumentation::Event{.name = "early"}; });
			return;
		};
		return_early();
		try
		{
			auto scope = instrumentation::MakeScopeWith(
				[&] { return recorder; },
				[] { return instrumentation::Event{.name = "exception"}; });
			throw std::runtime_error("scope test");
		}
		catch (const std::runtime_error&)
		{
		}
		if (recorder->ends.size() != ended + 2)
			return 9;
		auto failing = std::make_shared<FailingBackend>();
		try
		{
			instrumentation::EmitWith<instrumentation::Signal::marker>([&] { return failing; }, event);
			return 10;
		}
		catch (const std::runtime_error&)
		{
		}
		try
		{
			auto scope = instrumentation::MakeScopeWith([&] { return failing; }, event);
			return 11;
		}
		catch (const std::runtime_error&)
		{
		}
		if (failing->ends != 0)
			return 12;
		{
			auto lifetime = std::make_shared<Recorder>();
			std::weak_ptr<Recorder> observer = lifetime;
			instrumentation::SetDefault([&] { return lifetime; });
			{
				auto scope = instrumentation::MakeScope(
					[] { return instrumentation::Event{.name = "lifetime"}; });
				instrumentation::SetDefault([] { return instrumentation::Handle{}; });
				lifetime.reset();
				if (observer.expired())
					return 6;
			}
			if (!observer.expired())
				return 7;
		}
		{
			std::vector<std::jthread> threads;
			for (int index = 0; index < 4; ++index)
			{
				threads.emplace_back([&] {
					for (int count = 0; count < 10; ++count)
					{
						instrumentation::EmitWith<instrumentation::Signal::counter>(
							[&] { return recorder; },
							[] { return instrumentation::Event{.name = "concurrent", .value = 1}; });
					}
				});
			}
		}
		if (recorder->signals.size() != 50)
			return 8;
		{
			auto first = std::make_shared<Recorder>();
			auto second = std::make_shared<Recorder>();
			instrumentation::SetDefault([&] { return first; });
			{
				std::jthread replace([&] {
					for (int count = 0; count < 1000; ++count)
						instrumentation::SetDefault([&] { return count % 2 ? first : second; });
				});
				std::vector<std::jthread> writers;
				for (int index = 0; index < 4; ++index)
					writers.emplace_back([] {
						for (int count = 0; count < 250; ++count)
						{
							auto scope = instrumentation::MakeScope(
								[] { return instrumentation::Event{.name = "replacement"}; });
						}
					});
			}
			instrumentation::SetDefault([] { return instrumentation::Handle{}; });
			if (first->ends.size() != first->next || second->ends.size() != second->next
				|| first->next + second->next != 1000)
				return 16;
			for (const auto& target : {first, second})
			{
				std::ranges::sort(target->ends);
				for (std::size_t index = 0; index < target->ends.size(); ++index)
					if (target->ends[index] != index + 1)
						return 17;
			}
		}
	}
	else if (payloads != 0 || handles != 0 || !recorder->signals.empty())
		return 4;
	auto foundation = std::make_shared<Recorder>();
	instrumentation::SetDefault([&] { return foundation; });
	peri::ThreadLocal<int> value;
	(void)value.Get();
	(void)value.Get();
	instrumentation::SetDefault([] { return instrumentation::Handle{}; });
	if constexpr (instrumentation::enabled)
	{
		if (foundation->events.size() != 1
			|| foundation->events.front().signal != instrumentation::Signal::marker
			|| foundation->events.front().name != "periapsis.thread_local.initialized")
			return 13;
	}
	else if (!foundation->events.empty())
		return 14;
	if constexpr (instrumentation::enabled)
	{
		auto reentrant = std::make_shared<ReentrantBackend>();
		instrumentation::SetDefault([reentrant] { return reentrant; });
		peri::ThreadLocal<int> value(17);
		if (value.Get() != 17 || reentrant->values.size() != 128)
			return 15;
	}
	return 0;
}
