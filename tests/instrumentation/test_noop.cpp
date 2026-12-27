import std;
import synodic.instrumentation;

namespace instrumentation = peri::instrumentation;

instrumentation::Handle UnavailableBackend();
instrumentation::Event UnavailablePayload();

struct UnavailableCollector
{
	void Counter(const instrumentation::Event&);
	void Gauge(const instrumentation::Event&);
	void Histogram(const instrumentation::Event&);
	void Log(const instrumentation::Event&);
	void Marker(const instrumentation::Event&);
	std::uint64_t Begin(const instrumentation::Event&);
	void End(std::uint64_t) noexcept;
};

int Control(int value) noexcept
{
	return value + 1;
}

int DefaultSignals(int value)
{
	auto payload = [] { return UnavailablePayload(); };
	instrumentation::Emit<instrumentation::Signal::log>(payload);
	instrumentation::Emit<instrumentation::Signal::marker>(payload);
	instrumentation::Emit<instrumentation::Signal::counter>(payload);
	instrumentation::Emit<instrumentation::Signal::gauge>(payload);
	instrumentation::Emit<instrumentation::Signal::histogram>(payload);
	auto scope = instrumentation::MakeScope(payload);
	return value + 1;
}

int ExplicitSignals(int value)
{
	auto backend = [] { return UnavailableBackend(); };
	auto payload = [] { return UnavailablePayload(); };
	instrumentation::SetDefault(backend);
	instrumentation::EmitWith<instrumentation::Signal::log>(backend, payload);
	instrumentation::EmitWith<instrumentation::Signal::marker>(backend, payload);
	instrumentation::EmitWith<instrumentation::Signal::counter>(backend, payload);
	instrumentation::EmitWith<instrumentation::Signal::gauge>(backend, payload);
	instrumentation::EmitWith<instrumentation::Signal::histogram>(backend, payload);
	auto scope = instrumentation::MakeScopeWith(backend, payload);
	return value + 1;
}

int WriterSignals(int value)
{
	std::shared_ptr<UnavailableCollector> collector;
	instrumentation::Writer writer(collector);
	auto payload = [] { return UnavailablePayload(); };
	writer.Counter(payload);
	writer.Gauge(payload);
	writer.Histogram(payload);
	writer.Log(payload);
	writer.Marker(payload);
	auto scope = writer.Scope(payload);
	return value + 1;
}

int main()
{
	return DefaultSignals(2) != Control(2) || ExplicitSignals(2) != Control(2)
		|| WriterSignals(2) != Control(2);
}
