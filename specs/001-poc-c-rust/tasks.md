# Tasks: Bare Metal Embedded Plugin System with C Host and Rust Plugins

**Input**: Design documents from `/specs/001-poc-c-rust/`
**Prerequisites**: plan.md (required), research.md, data-model.md, contracts/

## Execution Flow (main)
```
1. Load plan.md from feature directory
   → Extract: C (C99/C11), Rust (1.75+), ARM AArch64 bare metal
   → Structure: Single project (embedded system)
2. Load optional design documents:
   → data-model.md: Plugin Header, Export Table, Plugin Registry entities
   → contracts/: plugin-interface.h, plugin-abi.md
   → research.md: Raw binary format, PIE strategy, toolchain decisions
3. Generate tasks by category:
   → Setup: plugin-builder tool, build infrastructure
   → Tests: contract validation tests, ABI compliance tests
   → Core: host loader, plugin framework, sample plugin
   → Integration: QEMU testing, size validation
   → Polish: optimizations, documentation
4. Apply task rules:
   → Different files = mark [P] for parallel
   → Same file = sequential (no [P])
   → Tests before implementation (TDD)
5. Number tasks sequentially (T001, T002...)
6. Generate dependency graph
7. Create parallel execution examples
8. Validate task completeness
9. Return: SUCCESS (tasks ready for execution)
```

## Format: `[ID] [P?] Description`
- **[P]**: Can run in parallel (different files, no dependencies)
- Include exact file paths in descriptions

## Path Conventions
- **Host code**: `host/` at repository root
- **Plugins**: `plugins/` at repository root
- **Tools**: `tools/` at repository root
- **Tests**: `tests/` at repository root

## Phase 3.1: Setup and Infrastructure
- [x] T001 Create plugin-builder tool structure in tools/plugin-builder/
- [x] T002 Implement plugin-builder ELF parser using goblin crate in tools/plugin-builder/src/elf_parser.rs
- [x] T003 Implement plugin-builder header generator in tools/plugin-builder/src/header.rs
- [x] T004 Implement plugin-builder main CLI in tools/plugin-builder/src/main.rs
- [x] T005 [P] Create host project structure in host/ with Makefile
- [x] T006 [P] Create sample_math plugin structure in plugins/sample_math/
- [x] T007 [P] Configure ARM AArch64 cross-compilation toolchain in host/toolchain.mk
- [x] T008 [P] Create linker script for plugins in plugins/plugin.ld
- [x] T009 [P] Setup QEMU test environment configuration in tests/qemu-config.mk

## Phase 3.2: Tests First (TDD) ⚠️ MUST COMPLETE BEFORE 3.3
**CRITICAL: These tests MUST be written and MUST FAIL before ANY implementation**
- [x] T010 [P] Contract test for plugin header validation in tests/contract/test_header_validation.c
- [x] T011 [P] Contract test for export table parsing in tests/contract/test_export_table.c
- [x] T012 [P] Contract test for plugin loading in tests/contract/test_plugin_load.c
- [x] T013 [P] ABI compliance test for structure alignment in tests/abi/test_alignment.c
- [x] T014 [P] ABI compliance test for calling convention in tests/abi/test_calling_convention.c
- [x] T015 [P] Size constraint test (<16KB total) in tests/size/test_size_limits.sh
- [x] T016 [P] Integration test for plugin initialization in tests/integration/test_plugin_init.c
- [x] T017 [P] Integration test for host-plugin communication in tests/integration/test_host_plugin.c

## Phase 3.3: Core Implementation (ONLY after tests are failing)
- [x] T018 Implement plugin header structure in host/src/plugin_header.h
- [x] T019 Implement plugin header validation in host/src/plugin_validator.c
- [x] T020 Implement CRC32 checksum calculation in host/src/checksum.c
- [x] T021 Implement plugin registry in host/src/plugin_registry.c
- [x] T022 Implement plugin loader core in host/src/plugin_loader.c
- [x] T023 Implement host interface callbacks in host/src/host_interface.c
- [x] T024 Implement main host application in host/src/main.c
- [ ] T025 [P] Implement sample_math plugin lib.rs (rlib target) in plugins/sample_math/src/lib.rs
- [ ] T026 [P] Implement sample_math plugin main.rs (binary target) in plugins/sample_math/src/main.rs
- [ ] T027 [P] Configure sample_math Cargo.toml for dual targets in plugins/sample_math/Cargo.toml
- [ ] T028 [P] Implement minimal_poc plugin for framework validation in plugins/minimal_poc/

## Phase 3.4: Integration
- [ ] T029 Integrate plugin-builder into build system in Makefile
- [ ] T030 Connect host loader with plugin registry in host/src/plugin_system.c
- [ ] T031 Implement plugin slot management (4 slots @ 2KB) in host/src/memory_manager.c
- [ ] T032 Setup QEMU boot sequence in tests/boot/startup.S
- [ ] T033 Create system binary combining host and plugins in build/combine.sh
- [ ] T034 Implement runtime plugin validation in host/src/runtime_validator.c

## Phase 3.5: Polish
- [ ] T035 [P] Size optimization pass on host binary in host/
- [ ] T036 [P] Size optimization pass on plugin binaries in plugins/
- [ ] T037 [P] Create size report generation script in tools/size-report.sh
- [ ] T038 [P] Performance profiling with QEMU in tests/performance/profile.sh
- [ ] T039 [P] Memory leak detection in tests/memory/leak-check.sh
- [ ] T040 [P] Update quickstart documentation in docs/quickstart.md
- [ ] T041 Validate total system size < 16KB
- [ ] T042 Run complete test suite and ensure all pass

## Dependencies
- Plugin-builder tool (T001-T004) blocks plugin creation (T025-T028)
- Tests (T010-T017) before implementation (T018-T028)
- T018 blocks T019-T024 (header structure needed first)
- T022 blocks T030 (loader before integration)
- T029 blocks T033 (build system before combining)
- All implementation before size optimization (T035-T036)
- Everything blocks final validation (T041-T042)

## Parallel Execution Examples

### Setup Phase (T005-T009)
```bash
# Launch infrastructure setup in parallel:
Task: "Create host project structure in host/ with Makefile"
Task: "Create sample_math plugin structure in plugins/sample_math/"
Task: "Configure ARM AArch64 cross-compilation toolchain in host/toolchain.mk"
Task: "Create linker script for plugins in plugins/plugin.ld"
Task: "Setup QEMU test environment configuration in tests/qemu-config.mk"
```

### Test Phase (T010-T017)
```bash
# Launch all tests in parallel (TDD - must fail initially):
Task: "Contract test for plugin header validation in tests/contract/test_header_validation.c"
Task: "Contract test for export table parsing in tests/contract/test_export_table.c"
Task: "Contract test for plugin loading in tests/contract/test_plugin_load.c"
Task: "ABI compliance test for structure alignment in tests/abi/test_alignment.c"
Task: "ABI compliance test for calling convention in tests/abi/test_calling_convention.c"
Task: "Size constraint test (<16KB total) in tests/size/test_size_limits.sh"
Task: "Integration test for plugin initialization in tests/integration/test_plugin_init.c"
Task: "Integration test for host-plugin communication in tests/integration/test_host_plugin.c"
```

### Plugin Implementation (T025-T028)
```bash
# Launch plugin implementations in parallel:
Task: "Implement sample_math plugin lib.rs (rlib target) in plugins/sample_math/src/lib.rs"
Task: "Implement sample_math plugin main.rs (binary target) in plugins/sample_math/src/main.rs"
Task: "Configure sample_math Cargo.toml for dual targets in plugins/sample_math/Cargo.toml"
Task: "Implement minimal_poc plugin for framework validation in plugins/minimal_poc/"
```

### Polish Phase (T035-T040)
```bash
# Launch optimization and documentation in parallel:
Task: "Size optimization pass on host binary in host/"
Task: "Size optimization pass on plugin binaries in plugins/"
Task: "Create size report generation script in tools/size-report.sh"
Task: "Performance profiling with QEMU in tests/performance/profile.sh"
Task: "Memory leak detection in tests/memory/leak-check.sh"
Task: "Update quickstart documentation in docs/quickstart.md"
```

## Notes
- [P] tasks = different files, no dependencies
- Plugin-builder tool is critical path - build first
- Verify tests fail before implementing
- Monitor binary sizes continuously
- Commit after each task
- Use `aarch64-none-elf-gcc` NOT `aarch64-linux-gnu-gcc`

## Task Generation Rules
*Applied during main() execution*

1. **From Contracts**:
   - plugin-interface.h → header validation test, loader implementation
   - plugin-abi.md → ABI compliance tests, calling convention tests

2. **From Data Model**:
   - Plugin Header entity → header structure, validation
   - Export Table entity → export parsing, symbol resolution
   - Plugin Registry entity → registry implementation, slot management

3. **From Quickstart Scenarios**:
   - Framework validation → minimal_poc plugin
   - Dual-target support → lib.rs + main.rs structure
   - QEMU testing → boot sequence, test harness

4. **Ordering**:
   - Tool creation → Setup → Tests → Core → Integration → Polish
   - Plugin-builder blocks plugin creation
   - Tests block implementation (TDD)
   - Size validation at the end

## Validation Checklist
*GATE: Checked before execution*

- [x] All contracts have corresponding tests (T010-T014)
- [x] All entities have implementation tasks (T018-T022)
- [x] All tests come before implementation (T010-T017 before T018-T028)
- [x] Parallel tasks truly independent (different files)
- [x] Each task specifies exact file path
- [x] No task modifies same file as another [P] task
- [x] Plugin-builder tool created first (critical dependency)
- [x] Size constraints validated (T015, T041)
- [x] Dual-target plugin support included (T025-T027)