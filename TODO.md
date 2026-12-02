# TODO

Roadmap for the ECS library. The end goal is to use it as a **plugin in an Unreal
Engine 5 project**, so the core stays engine-agnostic (plain C++20, no UE headers)
and a thin UE module wraps it later.

Legend: `[x]` done, `[~]` in progress, `[ ]` not started.

---

## 1. Done

### Build & tests
- [x] CMake static library target `ecs` (C++20, `/W4` / `-Wall -Wextra -Wpedantic`)
- [x] GoogleTest via `FetchContent`, pinned tag + `URL_HASH`, `gtest_discover_tests`
- [x] Shared `ecs_warnings` INTERFACE target linked by library, example and tests;
      warnings are errors when top-level (`ECS_WARNINGS_AS_ERRORS`)
- [x] Test suites: `SparseSet`, `EntityManager`, `ComponentTypeId`, `ComponentPool`
      (incl. move-only / non-trivial types), `Registry`, `View`

### Core types (`types.hpp`, `constants.hpp`)
- [x] `Entity` handle = index + generation, `is_valid()`, `operator==`
- [x] Compile-time limits `kMaxComponents` (64), `kMaxEntities` (10000)

### Entities (`entity_manager.hpp/.cpp`)
- [x] Create / destroy / `is_alive` with generation check
- [x] Index recycling through a free-list
- [x] Generation exhaustion guard (index retired at `kMaxGeneration`)

### Storage (`sparse_set`, `component_pool`)
- [x] `SparseSet`: insert, erase (swap-and-pop), `index_of`, dense `entities()` span
- [x] `IComponentPool` type-erased base (non-copyable, non-movable)
- [x] `ComponentPool<T>`: `try_emplace` (rolls back on throw), `try_get`, `erase`,
      `contains`, `components()` span; `static_assert`s on nothrow move/destroy

### Component identity (`component_type_id.hpp`)
- [x] Compile-time FNV-1a hash of the type name (no RTTI needed, good for UE)

### Registry (`registry.hpp/.cpp`)
- [x] Entity lifetime forwarding, destroying an entity erases it from every pool
- [x] `register_component`, `find_index`, `find_pool`
- [x] `add_component`, `get_component`, `remove_component`, `has_component`
- [x] `view<Ts...>()`

### View (`view.hpp`)
- [x] Iterates the smallest pool, checks the others with `contains`
- [x] Reverse iteration so removing/destroying the *current* entity is safe
- [x] `size_hint()`, `empty()`, documented mutation rules

---

## 2. Core library — remaining work

### 2.1 Scheduler / systems
- [x] Implement `Scheduler::add_system<T>(Args&&...)` (in the header, it's a template);
      `static_assert` that `T` derives from `ISystem`
- [x] Implement `Scheduler::update(Registry&, float)` — run systems in insertion order
- [x] Systems receive a `SystemContext` (registry, command buffer, delta time)
- [x] `system_base.hpp`: forward-declare `Registry` instead of including `registry.hpp`
- [x] Decide copy/move rules for `Scheduler` and `ISystem` (rule of five)
- [x] `tests/scheduler_test.cpp`: order of execution, delta time forwarding, systems
      see registry changes from earlier systems, `add_system` constraint
- [ ] Later: enable/disable a system, named phases (e.g. PrePhysics / Update / PostUpdate)
      to map onto UE tick groups

### 2.2 Example
- [x] Write `examples/main.cpp` (a few components + one system + a loop), then turn
      `ECS_BUILD_EXAMPLES` on

### 2.3 Safe structural changes
- [x] `CommandBuffer` (deferred destroy/add/remove; `create_entity` stays direct) with
      `detail::ICommand` commands in `commands.hpp`
- [x] Scheduler owns the buffer and applies it after each system
- [x] Tests: `tests/command_buffer_test.cpp` + command buffer section of `scheduler_test.cpp`
- [x] Shorten the `View::each` doc comment rules and point to `CommandBuffer`
- [x] Use the buffer in `examples/main.cpp` (spawner adds components, despawn destroys out-of-bounds entities)
- [ ] Later, only if a benchmark asks: fewer allocations (byte arena instead of one
      `unique_ptr` per command), double-buffered `apply` to keep capacity

### 2.4 Registry / View features
- [ ] `const` view (`view()` on a `const Registry&`, yields `const T&`)
- [ ] Exclusion filter (e.g. entities with `A` but without `B`)
- [ ] `Registry::clear()` / destroy all entities (needed when a UE world is torn down)
- [ ] `alive_count()` exposed on `Registry` (debug/stat display)
- [ ] Optional: singleton/resource storage (global data like input, time, config)
- [ ] Optional: component added/removed callbacks (useful to sync with UE actors)

### 2.5 Ownership semantics
- [ ] Implement move operations for `SparseSet` and `EntityManager` (both currently
      delete copy and move); decide whether `Registry` should be movable (a UE subsystem
      will own it, so movable-but-not-copyable is a reasonable target)

### 2.6 Configuration & error policy
- [ ] Make capacity a runtime/constructor parameter instead of `kMaxEntities`
      (each `SparseSet` currently allocates `kMaxEntities` slots per pool)
- [ ] Exception policy: UE builds with exceptions **disabled** by default. Either keep
      `try/catch` behind a macro (e.g. `ECS_EXCEPTIONS`) or document that the module
      must set `bEnableExceptions = true`
- [ ] Replace raw `assert` with an `ECS_ASSERT` macro so the UE module can map it to `check()`

### 2.7 Housekeeping
- [x] Move the `static_assert`s marked `//todo: move in a test file` from
      `component_type_id.hpp` into `tests/component_type_id_test.cpp`
- [x] Every header directly includes what it uses (no reliance on another header's includes)
- [x] Remove unused includes (`<iostream>` in `entity_manager.cpp`, `<utility>` in
      `view.hpp`, `registry.hpp` in `scheduler.cpp`; `constants.hpp` moved from
      `entity_manager.hpp` to the `.cpp` that uses it)
- [ ] Add missing direct include: `command_buffer.hpp` in `scheduler_test.cpp` (uses
      `context.commands`)
- [x] Consistent include style (`<ecs/...>` everywhere)
- [x] Update `README.md` (still says there are no sources/build config; no `docs/` folder yet)
- [x] Typos: "assingment" (`component_pool.hpp`), "registrys'" (`types.hpp`)
- [x] Comment cleanup: removed empty `@param`/`@tparam` tags, comments that restated the
      code, dead code, and the scaffold `include/ecs/README.md`; fixed outdated comments
- [ ] Test generation exhaustion and the `kMaxEntities` / `kMaxComponents` limits

### 2.8 Performance (once features are stable)
- [ ] Simple benchmark (create N entities, iterate a 2-3 component view)
- [ ] Consider replacing the linear `find_index` search with a direct lookup
- [ ] Release build check with optimizations

---

## 3. Unreal Engine 5 integration

Keep this as a **separate layer**: the core library never includes UE headers.

### 3.1 Plugin skeleton
- [ ] Create `Plugins/ECS/` in the UE project: `ECS.uplugin`, `Source/ECS/ECS.Build.cs`,
      module class implementing `IModuleInterface`
- [ ] Choose how the core is consumed:
  - recommended: compile the core sources directly inside the module
    (`Public/` for headers, `Private/` for `.cpp`) — no CRT / toolchain mismatch
  - alternative: `ThirdParty` module linking a prebuilt static lib (needs one build per
    platform/config)
- [ ] `Build.cs`: `CppStandard = CppStandardVersion.Cpp20` (UE 5.3+ default), decide
      `bEnableExceptions` (see 2.6)
- [ ] Verify it compiles under UE's stricter warnings (shadowed variables are errors,
      implicit conversions, unused parameters)
- [ ] Verify `component_type_id` works with UE types (`FVector`, `FTransform`, USTRUCTs)

### 3.2 Runtime ownership
- [ ] `UTickableWorldSubsystem` (or `UWorldSubsystem` + tick function) that owns one
      `Registry` and one `Scheduler` per world and calls `Scheduler::update` with `DeltaTime`
- [ ] Clear the registry on world teardown (`Deinitialize`)
- [ ] Map scheduler phases onto UE tick groups if 2.1 phases are implemented

### 3.3 Bridging ECS <-> Unreal
- [ ] Blueprint-friendly handle: `USTRUCT(BlueprintType) FEcsEntity` wrapping index + generation
- [ ] Actor <-> entity link (e.g. a `UActorComponent` that creates an entity on `BeginPlay`
      and destroys it on `EndPlay`)
- [ ] Sync systems: write transforms back to actors, or render many entities via
      `UInstancedStaticMeshComponent` / `UHierarchicalInstancedStaticMeshComponent`
- [ ] **GC safety**: components must not hold raw `UObject*` (the garbage collector
      can't see them). Use `TWeakObjectPtr`, or have the subsystem report references
      via `FGCObject::AddReferencedObjects`
- [ ] Game-thread only at first; document it

### 3.4 Tooling
- [ ] `TRACE_CPUPROFILER_EVENT_SCOPE` per system for Unreal Insights
- [ ] Stat counters (alive entities, per-pool sizes)
- [ ] Optional: Gameplay Debugger category or editor panel listing entities/components
- [ ] Optional: UE automation tests mirroring the GoogleTest suites

---

## 4. Later / maybe
- Multithreaded system execution (needs read/write access declarations per system)
- Serialization (component IDs are compiler-specific — would need explicit stable IDs)
- Entity hierarchy / relationships
