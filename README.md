# ECS C++

A C++20 entity component system, written as a learning project and structured as a
reusable static library. It is meant to become the core of an Unreal Engine 5 plugin,
so the library itself stays engine-agnostic: plain C++20, no UE headers.

## Features

- **Entities**: index + generation handles, so stale handles are detected after an index is reused.
- **Components**: one sparse-set pool per component type; type ids are compile-time
  hashes of the type name (no RTTI).
- **Registry**: create/destroy entities; add, get, remove and check components.
- **Views**: `registry.view<A, B>().each(fn)` visits every entity that has all the listed components.
- **Systems**: `ISystem` subclasses run in insertion order by a `Scheduler`.
- **Command buffer**: structural changes recorded during iteration and applied after each system.

The roadmap (done and remaining work) lives in [TODO.md](TODO.md).

## Project layout

```text
include/ecs/  Public headers (template definitions live here too)
src/          Compiled implementation
tests/        GoogleTest suites, one file per class
examples/     Small programs using the library
```

## Build and run

Requires CMake 3.23+ and a C++20 compiler. GoogleTest is downloaded at configure time.

```sh
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug          # run the tests
./build/Debug/ecs_example                # run the example (path for multi-config generators)
```

Tests and examples are built by default only when this is the top-level project.
Override with `-DECS_BUILD_TESTS=OFF` / `-DECS_BUILD_EXAMPLES=OFF`.

## Conventions

- Library code lives in the `ecs` namespace; internals in `ecs::detail`.
- Public headers are included as `<ecs/header.hpp>` and must be self-contained.
- Templates are defined in their headers; everything else goes in `src/`.
- Component types go in a named namespace, never an anonymous one (see `component_type_id()`).
- Formatting follows `.clang-format`; editor basics follow `.editorconfig`.
