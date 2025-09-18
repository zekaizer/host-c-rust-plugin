
# Implementation Plan: Bare Metal Embedded Plugin System with C Host and Rust Plugins

**Branch**: `001-poc-c-rust` | **Date**: 2025-01-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `/specs/001-poc-c-rust/spec.md`

## Execution Flow (/plan command scope)
```
1. Load feature spec from Input path
   → If not found: ERROR "No feature spec at {path}"
2. Fill Technical Context (scan for NEEDS CLARIFICATION)
   → Detect Project Type from context (web=frontend+backend, mobile=app+api)
   → Set Structure Decision based on project type
3. Fill the Constitution Check section based on the content of the constitution document.
4. Evaluate Constitution Check section below
   → If violations exist: Document in Complexity Tracking
   → If no justification possible: ERROR "Simplify approach first"
   → Update Progress Tracking: Initial Constitution Check
5. Execute Phase 0 → research.md
   → If NEEDS CLARIFICATION remain: ERROR "Resolve unknowns"
6. Execute Phase 1 → contracts, data-model.md, quickstart.md, agent-specific template file (e.g., `CLAUDE.md` for Claude Code, `.github/copilot-instructions.md` for GitHub Copilot, `GEMINI.md` for Gemini CLI, `QWEN.md` for Qwen Code or `AGENTS.md` for opencode).
7. Re-evaluate Constitution Check section
   → If new violations: Refactor design, return to Phase 1
   → Update Progress Tracking: Post-Design Constitution Check
8. Plan Phase 2 → Describe task generation approach (DO NOT create tasks.md)
9. STOP - Ready for /tasks command
```

**IMPORTANT**: The /plan command STOPS at step 7. Phases 2-4 are executed by other commands:
- Phase 2: /tasks command creates tasks.md
- Phase 3-4: Implementation execution (manual or via tools)

## Summary
Create a bare metal embedded plugin system where a C host application can dynamically load and execute Rust plugin binaries at runtime, optimized for minimal memory footprint (16KB target) on ARM AArch64 architecture. The system uses Position Independent Executable (PIE) plugins with LTO optimization and a generic plugin interface for extensibility.

## Technical Context
**Language/Version**: C (C99/C11) for host, Rust (1.75+) for plugins
**Primary Dependencies**: None (bare metal, no OS dependencies)
**Storage**: N/A (bare metal, no filesystem)
**Testing**: Custom test harness for bare metal, QEMU for simulation
**Target Platform**: ARM AArch64 bare metal (qemu-system-aarch64)
**Project Type**: single (embedded system)
**Performance Goals**: Binary size < 16KB total
**Constraints**: No OS, no heap allocation, position-independent code, LTO optimization required
**Scale/Scope**: PoC with sample plugin, extensible interface design

**Additional Requirements from User**:
- Rust plugins must support dual targets (binary AND rlib)
- Binary for C host loading (raw format)
- rlib for Rust-to-Rust usage (native library)
- LTO and other optimizations for minimal code size
- PIE (Position Independent Executable) for relocatable plugins
- Generic interface and loader for plugin system
- C host implementation
- Sample plugin for testing and validation

## Constitution Check
*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Since the constitution file is a template and not filled out for this project, we'll proceed with general best practices:
- ✅ Modular design with clear plugin interface
- ✅ Testable via QEMU simulation
- ✅ Simple PoC approach, starting with minimal functionality
- ✅ Clear separation between host and plugin responsibilities

## Project Structure

### Documentation (this feature)
```
specs/[###-feature]/
├── plan.md              # This file (/plan command output)
├── research.md          # Phase 0 output (/plan command)
├── data-model.md        # Phase 1 output (/plan command)
├── quickstart.md        # Phase 1 output (/plan command)
├── contracts/           # Phase 1 output (/plan command)
└── tasks.md             # Phase 2 output (/tasks command - NOT created by /plan)
```

### Source Code (repository root)
```
# Option 1: Single project (DEFAULT)
src/
├── models/
├── services/
├── cli/
└── lib/

tests/
├── contract/
├── integration/
└── unit/

# Option 2: Web application (when "frontend" + "backend" detected)
backend/
├── src/
│   ├── models/
│   ├── services/
│   └── api/
└── tests/

frontend/
├── src/
│   ├── components/
│   ├── pages/
│   └── services/
└── tests/

# Option 3: Mobile + API (when "iOS/Android" detected)
api/
└── [same as backend above]

ios/ or android/
└── [platform-specific structure]
```

**Structure Decision**: Option 1 (Single project) - Embedded system architecture

## Phase 0: Outline & Research
1. **Extract unknowns from Technical Context** above:
   - For each NEEDS CLARIFICATION → research task
   - For each dependency → best practices task
   - For each integration → patterns task

2. **Generate and dispatch research agents**:
   ```
   For each unknown in Technical Context:
     Task: "Research {unknown} for {feature context}"
   For each technology choice:
     Task: "Find best practices for {tech} in {domain}"
   ```

3. **Consolidate findings** in `research.md` using format:
   - Decision: [what was chosen]
   - Rationale: [why chosen]
   - Alternatives considered: [what else evaluated]

**Output**: research.md with all NEEDS CLARIFICATION resolved

## Phase 1: Design & Contracts
*Prerequisites: research.md complete*

1. **Extract entities from feature spec** → `data-model.md`:
   - Entity name, fields, relationships
   - Validation rules from requirements
   - State transitions if applicable

2. **Generate API contracts** from functional requirements:
   - For each user action → endpoint
   - Use standard REST/GraphQL patterns
   - Output OpenAPI/GraphQL schema to `/contracts/`

3. **Generate contract tests** from contracts:
   - One test file per endpoint
   - Assert request/response schemas
   - Tests must fail (no implementation yet)

4. **Extract test scenarios** from user stories:
   - Each story → integration test scenario
   - Quickstart test = story validation steps

5. **Update agent file incrementally** (O(1) operation):
   - Run `.specify/scripts/bash/update-agent-context.sh claude` for your AI assistant
   - If exists: Add only NEW tech from current plan
   - Preserve manual additions between markers
   - Update recent changes (keep last 3)
   - Keep under 150 lines for token efficiency
   - Output to repository root

**Output**: data-model.md, /contracts/*, failing tests, quickstart.md, agent-specific file

## Phase 2: Task Planning Approach
*This section describes what the /tasks command will do - DO NOT execute during /plan*

**Task Generation Strategy**:
- Load `.specify/templates/tasks-template.md` as base
- Generate tasks from Phase 1 design docs (contracts, data model, quickstart)
- Plugin-builder tool development (Rust, ELF parsing, header generation)
- Build system setup tasks (Makefile, Cargo.toml, integration with plugin-builder)
- Host implementation tasks (loader, registry, interface)
- Plugin implementation tasks (dual-target: binary + rlib)
- Testing tasks (QEMU setup, integration tests)

**Ordering Strategy**:
- Infrastructure first: Build configuration and tooling
- Host before plugins: Core system before extensions
- Tests alongside implementation: Verify each component
- Size validation throughout: Monitor binary size

**Estimated Output**: 20-25 numbered, ordered tasks in tasks.md

**Key Task Categories**:
1. Plugin-builder tool (Rust-based post-processor)
2. Build Infrastructure (Makefile, Cargo config, linker scripts)
3. Host Core (plugin loader, registry, validation)
4. Plugin Framework (dual-target setup: binary + rlib)
5. Sample Plugin (math operations - both binary and rlib)
6. Testing (C host with binary, Rust app with rlib, QEMU validation)

**IMPORTANT**: This phase is executed by the /tasks command, NOT by /plan

## Phase 3+: Future Implementation
*These phases are beyond the scope of the /plan command*

**Phase 3**: Task execution (/tasks command creates tasks.md)  
**Phase 4**: Implementation (execute tasks.md following constitutional principles)  
**Phase 5**: Validation (run tests, execute quickstart.md, performance validation)

## Complexity Tracking
*Fill ONLY if Constitution Check has violations that must be justified*

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| [e.g., 4th project] | [current need] | [why 3 projects insufficient] |
| [e.g., Repository pattern] | [specific problem] | [why direct DB access insufficient] |


## Progress Tracking
*This checklist is updated during execution flow*

**Phase Status**:
- [x] Phase 0: Research complete (/plan command)
- [x] Phase 1: Design complete (/plan command)
- [x] Phase 2: Task planning complete (/plan command - describe approach only)
- [ ] Phase 3: Tasks generated (/tasks command)
- [ ] Phase 4: Implementation complete
- [ ] Phase 5: Validation passed

**Gate Status**:
- [x] Initial Constitution Check: PASS
- [x] Post-Design Constitution Check: PASS
- [x] All NEEDS CLARIFICATION resolved
- [x] Complexity deviations documented (none required)

## Deliverables Size Report
*IMPORTANT: Must provide detailed size metrics for all generated artifacts*

### Expected Size Breakdown
- **Host binary**: < 8KB (C implementation with plugin loader)
- **Sample plugin (ELF)**: ~66KB (before extraction - not used)
- **Sample plugin (raw)**: < 2KB (after objcopy -O binary)
- **Plugin overhead**: 32 bytes (custom header only)
- **Total system**: < 16KB (host + 4 plugins maximum)

### Size Comparison (Actual Test Results)
```
Format          Size        Notes
---------       -------     --------------------------------
ELF minimal     65,896 B    Stripped, optimized - TOO LARGE!
Raw binary      4 B         Same code, extracted
Overhead        16,474x     ELF completely unsuitable

With custom header:
Raw + header    36 B        Functional plugin with metadata
```

### Size Validation Requirements
1. **Build Output**: Every build must display:
   - Individual binary sizes
   - Total system size
   - Percentage of 16KB budget used

2. **Automated Checks**:
   - Build fails if any plugin > 2KB
   - Build fails if host > 8KB
   - Build fails if total > 16KB

3. **Size Report Generation**:
   ```bash
   make size-report  # Shows detailed breakdown
   ```

### Metrics to Track and Report
- **Per Component**:
  - Code size (.text)
  - Data size (.data)
  - BSS size (.bss)
  - Total size

- **System Level**:
  - Total flash usage
  - Runtime RAM usage
  - Stack usage per plugin (max 1KB)
  - Available slots remaining

### Size Optimization Techniques Applied
1. **Compilation**: `-Os`, LTO, dead code elimination
2. **Linking**: `--gc-sections`, custom linker script
3. **Format**: Raw binary instead of ELF (saves ~65KB!)
4. **Code**: no_std, panic=abort, minimal runtime

---
*Based on Constitution v2.1.1 - See `/memory/constitution.md`*
