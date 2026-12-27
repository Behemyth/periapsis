<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/synodic/periapsis/development/docs/images/periapsis-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="https://raw.githubusercontent.com/synodic/periapsis/development/docs/images/periapsis-light.svg">
    <img width=25% alt="Periapsis Logo" src="https://raw.githubusercontent.com/synodic/periapsis/development/docs/images/periapsis-light.svg">
  </picture>
  <br>
  <em>A companion to the C++ standard library.</em>
</p>

# Periapsis

A future-focused template library.

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE.md)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-blue.svg)](https://en.cppreference.com/w/cpp/23)

## Features

- **C++23 Modules** — Import the entire library with `import synodic.periapsis;`
- **Constexpr Everything** — Containers and algorithms designed for compile-time evaluation
- **Concept-Constrained** — Clear, enforceable type constraints throughout

## Setup

See [Setup](https://synodic.github.io/periapsis/setup) for setup instructions.

[![Install with Porringer](https://img.shields.io/badge/Install_with-Porringer-blue)](synodic://install?manifest=https://raw.githubusercontent.com/synodic/periapsis/development/tool/porringer/porringer.json)

## Development

Python is required for development. CMake and other tools are bundled with the python project. All tool management is available via `pdm` and `cppython`.

See [Development](https://synodic.github.io/periapsis/development) for build, test, and installation instructions.

Tests currently use both Honesty and GoogleTest. The remaining GoogleTest cases
include a floating-point comparison with GoogleTest's ULP semantics. Vector
benchmarks remain on Google Benchmark because equivalent timing and
optimization barriers have not been established for Honesty.

For contribution guidelines, see [CONTRIBUTING.md](https://github.com/synodic/.github/blob/stable/CONTRIBUTING.md).

## Instrumentation

The independent `synodic::instrumentation` target provides the
`synodic.instrumentation` module. It has no dependency on the main Periapsis
target or on a logging or telemetry implementation.

```cpp
import synodic.instrumentation;

namespace instrument = peri::instrumentation;

instrument::Emit<instrument::Signal::log>([] {
    return instrument::FormattedLog("render", instrument::Level::info, "frame {}", 42);
});

auto scope = instrument::MakeScope([] {
    return instrument::Event{.name = "render frame"};
});
```

For explicitly bound calls, `Writer` accepts a shared native collector with
named `Counter`, `Gauge`, `Histogram`, `Log`, `Marker`, `Begin`, and `End`
operations. The collector does not need a base class. The writer retains its
collector, and each scope retains it until completion. For example, given a
`std::shared_ptr` named `collector`:

```cpp
instrument::Writer writer(collector);
writer.Counter([] { return instrument::Event{.name = "frames", .value = 1}; });
auto frame = writer.Scope([] { return instrument::Event{.name = "frame"}; });
```

The application can install a shared backend with `SetDefault`, or callers
can supply a handle factory to `EmitWith` and `MakeScopeWith`. The legacy
`Backend` interface remains available. An explicit handle takes precedence
over the default. A missing handle skips the event factory. Replacing the
default does not destroy a backend while a scope still holds it. Clear the
default before shutting down its sinks. An integration can install a
`NativeHandle` containing an owner and its record, begin, and end callbacks.

Events support logs, markers, scopes, counters, gauges, and histogram
observations. Event names, messages, units, and attributes own their data.
Backend callbacks receive an event by reference and must copy it to retain it.
Callbacks must be thread-safe. Errors from recording or beginning a scope
propagate to the caller; scope completion is nonthrowing. Backends must avoid
recursively emitting through themselves. Pass a scope's
`Token()` as a child event's `parent_scope` to associate nested events.
Backends must return nonzero scope tokens; zero denotes no parent. Counter
increments must be finite and nonnegative when a backend is present.

`ThreadLocal::Get` emits the `periapsis.thread_local.initialized` marker when
it initializes a value for the current thread. If the backend throws, the
exception propagates and the value remains initialized.

`PERIAPSIS_INSTRUMENTATION` is `AUTO`, `ON`, or `OFF`. Single-configuration
builds default to enabled for Debug and Development and disabled otherwise.
Multi-configuration builds require an explicit `ON` or `OFF` and use that
policy for every configuration in the build tree. Conan's `instrumentation`
option accepts `auto`, `True`, or `False`. `auto` uses the
`user.synodic:configuration` Conan configuration when supplied, and otherwise
follows the Conan build type. The resolved automatic policy participates in
the package ID. A consumer that maps Development to Release dependencies must
provide that configuration or select the policy explicitly. Packages built
with different policies must not be mixed.

When disabled, lazy event and handle factories are not called. Pass expensive
expressions inside those factories: C++ still evaluates arguments constructed
before a call. The default backend is not consulted in disabled builds.

## Documentation

- [Containers](https://synodic.github.io/periapsis/containers) — Fixed, sparse, and lock-free containers
- [Graph Library](https://synodic.github.io/periapsis/graph) — Graph data structures and traversal
- [Automata](https://synodic.github.io/periapsis/automata) — Finite state machines
- [Algorithms](https://synodic.github.io/periapsis/algorithms) — Graph algorithms
- [Math](https://synodic.github.io/periapsis/math) — Linear algebra types
- [Concepts](https://synodic.github.io/periapsis/concepts) — Type constraints
- [Traits](https://synodic.github.io/periapsis/traits) — Metaprogramming utilities
- [Strings](https://synodic.github.io/periapsis/strings) — String utilities
- [Threading](https://synodic.github.io/periapsis/threading) — Thread utilities

## License

This project is licensed under the MIT License — see [LICENSE.md](LICENSE.md) for details.

Copyright © 2025 Synodic Software
