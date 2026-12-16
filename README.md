# AXIOM — Xbox Compatibility & Emulation Research

> **An experimental systems-engineering project exploring Xbox software compatibility, runtime reconstruction, graphics translation, and AI-assisted implementation.**

AXIOM is an ongoing research project investigating the software infrastructure required to run Xbox-targeted applications in a Windows environment.

The project explores a hybrid approach to compatibility engineering: reconstructing selected Xbox platform interfaces, implementing compatibility components using native host capabilities, and investigating the runtime and graphics behavior required for increasingly complete application execution.

At its core, the project combines native C++ development, experimental runtime components, subsystem integration, automated testing, and AI-assisted implementation through AXIOM-1.3B.

This repository documents the development of that infrastructure, its experiments, its implementation challenges, and its progression toward broader Xbox software compatibility.

**This is an experimental research project, not a finished Xbox emulator.** Individual implementations and integration experiments should not be interpreted as proof of complete hardware emulation or commercial game compatibility.

---

## 1. Project Vision

The long-term objective is to investigate the feasibility of executing Xbox-targeted software through a reconstructed compatibility environment.

Achieving this requires more than reproducing individual API functions. Xbox applications depend on interconnected platform services, graphics interfaces, memory behavior, input systems, asynchronous operations, storage mechanisms, and runtime assumptions.

The project therefore investigates several related engineering problems:

- Reconstructing selected Xbox GDK interfaces and expected behaviors.
- Bridging Xbox-oriented graphics operations to host graphics infrastructure.
- Investigating memory allocation and resource compatibility.
- Reproducing selected input, storage, package, and asynchronous services.
- Connecting individual implementations into an integrated runtime.
- Establishing repeatable experiments to evaluate correctness and identify implementation failures.
- Exploring AI-assisted development as a tool for accelerating systems implementation.

The central research question is:

**How much of the Xbox software environment can be reconstructed through a combination of native compatibility implementations, runtime translation, and experimentally validated subsystem integration?**

---

## 2. Architecture Overview

The project has evolved from an AI-assisted code-generation experiment into a broader compatibility-runtime research effort.

Its architecture can be understood through several interconnected layers.

### AI-Assisted Development Layer

AXIOM-1.3B is used as an AI-assisted development system to explore implementation approaches, generate candidate code, and support technical experimentation.

The project uses an existing model of approximately 1.3 billion parameters rather than claiming to train a new foundation model from scratch.

The development workflow includes:

- Technical specifications and implementation requirements.
- Model-assisted C++ candidate generation.
- Compilation and execution experiments.
- Targeted testing and validation.
- Review and refinement of generated implementations.

Generated code is treated as a candidate implementation, not as automatically correct output.

### Compatibility Runtime Layer

The compatibility runtime investigates the interfaces and services expected by Xbox-targeted applications.

Current experimental areas include:

- GDK interface compatibility.
- Runtime initialization and service forwarding.
- Package resolution and mounting.
- Asynchronous operations and task queues.
- Game-save functionality.
- Input and controller handling.
- Filesystem and storage abstractions.

### Graphics and Resource Layer

Graphics compatibility is a major part of the project.

The research explores how Xbox-oriented graphics behavior can interact with Windows graphics infrastructure.

Current experimental areas include:

- D3D12 compatibility wrappers.
- Command-queue integration.
- Presentation and frame pacing.
- Shader-container handling.
- DXIL and Shader Model 6 experiments.
- Texture tiling research.
- Virtual memory and placed-resource abstractions.

### Integration and Validation Layer

Individual components must eventually operate together.

Integration experiments are designed to investigate interactions between graphics, memory, input, storage, and runtime services.

The intention is to move beyond isolated API implementations toward a coherent execution environment.

---

## 3. Current Research Areas

The following sections describe the principal areas of implementation and investigation. Their presence in the repository does not imply that every interface is complete or behaviorally equivalent to an original Xbox implementation.

| Subsystem | Research focus |
|---|---|
| GDK compatibility | Reconstructing selected Xbox GDK interfaces and behaviors. |
| D3D12 bridge | Connecting compatibility interfaces with native graphics infrastructure. |
| Graphics presentation | Resource presentation, frame pacing, and swap-chain integration. |
| Shader infrastructure | Shader-container handling and DXIL / SM6 experiments. |
| Texture tiling | Investigating Xbox-oriented texture-layout and tiling behavior. |
| Memory compatibility | Virtual allocation and resource-placement experiments. |
| GameInput | Controller and input-interface forwarding. |
| XGameSave | Experimental save-service compatibility. |
| XAsync and task queues | Asynchronous operation and task-queue behavior. |
| XPackage | Package resolution, mounting, and availability. |
| DirectStorage | Storage and file-queue abstractions. |
| Filesystem compatibility | Xbox-oriented virtual filesystem experiments. |
| Process execution | Investigating package launching and import compatibility. |

These are evolving research areas. Their implementation depth, correctness, and validation status vary.

---

## 4. Integration Experiments

A central development objective is connecting multiple compatibility components into a single execution path.

The repository includes synthetic integration experiments intended to exercise combinations of graphics, input, memory, storage, and runtime functionality.

### Mini-AAA Integration Experiment

`tests/integration/test_mini_aaa_loop.cpp`

This experiment combines several components into a synthetic graphics application.

Its intended coverage includes:

- GameInput integration.
- XGameSave interaction.
- D3D12 device and command-queue compatibility.
- Shader compilation experiments.
- Shader-container handling.
- Virtual allocation and placed-resource operations.
- Graphics presentation.
- Frame pacing.
- Autosave behavior.

The experiment is intended to investigate whether multiple independently developed components can cooperate within one application workflow.

It is a synthetic integration demonstration, not a commercial AAA game or proof of complete Xbox compatibility.

### Triangle Compatibility Experiment

`tests/integration/test_simple_triangle_compat.cpp`

A second experiment investigates a smaller graphics and input execution path.

It focuses on combining a basic rendering workload with controller input and presentation behavior.

Together, these experiments provide a starting point for evaluating cross-subsystem integration.

**Important:** Test source code describes intended test behavior. A successful result should only be reported when the relevant binary has actually been built and executed, with its output and environment recorded.

---

## 5. Development and Validation Philosophy

AXIOM follows an incremental implementation approach.

The project distinguishes between several levels of technical progress:

1. **Implementation:** A component or interface has been written.
2. **Compilation:** The implementation successfully builds in the intended environment.
3. **Execution:** The resulting binary successfully executes.
4. **Behavioral validation:** Tests demonstrate that the implementation behaves as expected.
5. **Integration validation:** The component operates correctly alongside other subsystems.
6. **Compatibility validation:** Relevant Xbox-targeted software demonstrates reproducible compatibility.

These milestones are not interchangeable.

For example, successfully compiling a D3D12 wrapper does not establish that its COM behavior is correct. Similarly, a synthetic rendering test does not establish compatibility with an actual Xbox application.

The project aims to make progress measurable through reproducible behavior rather than source-code volume or generated implementation count.

---

## 6. Repository Structure

The repository contains the experimental runtime, supporting implementation components, testing infrastructure, and development tools.

Important areas include:

| Path | Purpose |
|---|---|
| `gate/` | AI-assisted implementation and validation infrastructure. |
| `bridge/` | Native compatibility and runtime bridge experiments. |
| `tests/` | Targeted and integration-level testing. |
| `tests/integration/` | Experiments combining multiple subsystems. |

Selected implementation files include:

- `bridge/gdk_bridge.cpp` — GDK and graphics compatibility experiments.
- `bridge/xg_rdna_tiling.cpp` — texture-tiling research.
- `bridge/xbox_vfs.cpp` — filesystem compatibility experiments.
- `bridge/axiom_run.cpp` — runtime execution infrastructure.

The repository is actively evolving, and its organization may change as individual components mature.

---

## 7. Technical Challenges

Several fundamental challenges remain central to this research.

### Behavioral Accuracy

Reproducing an interface is not equivalent to reproducing its behavior.

Compatibility requires correct handling of object lifetimes, synchronization, resource states, error conditions, memory semantics, and application expectations.

### Graphics Compatibility

Graphics translation involves more than forwarding rendering calls.

Resource formats, layouts, shader behavior, synchronization, presentation, and device-specific assumptions can all affect compatibility.

### Runtime Reconstruction

Xbox-targeted applications may depend on platform services that do not have direct Windows equivalents.

These services must be investigated individually and integrated without introducing inconsistent behavior.

### Cross-Subsystem Integration

A component that works independently may fail when interacting with another subsystem.

The project must therefore prioritize integration tests and realistic execution scenarios alongside isolated unit tests.

### Reproducibility

Experimental results should be supported by the source code, build environment, compiler information, execution logs, and test outcomes needed to reproduce them.

---

## 8. Current Limitations

AXIOM remains an experimental project.

The following distinctions are important:

- It is not currently presented as a complete hardware-level Xbox emulator.
- It does not claim universal Xbox application compatibility.
- Synthetic integration experiments are not equivalent to running commercial Xbox titles.
- Experimental API implementations may have incomplete behavior or unresolved correctness issues.
- Graphics and memory compatibility require further validation.
- AI-generated code requires human review, testing, and correction.
- Runtime performance and compatibility claims require reproducible measurements.

The project is intended to investigate these challenges rather than imply that they have already been solved.

---

## 9. Roadmap

The development roadmap focuses on progressing from experimental implementations toward increasingly reliable compatibility.

### Phase I — Infrastructure

- Strengthen the AI-assisted implementation workflow.
- Improve compilation and testing reliability.
- Standardize experiment records.
- Reduce environment-specific assumptions.
- Improve implementation documentation.

### Phase II — Subsystem Validation

- Validate GDK compatibility components.
- Improve graphics and presentation correctness.
- Investigate memory and resource semantics.
- Test input, storage, and asynchronous services.
- Expand deterministic subsystem tests.

### Phase III — Runtime Integration

- Connect compatibility components through a coherent runtime.
- Improve package and process execution.
- Investigate application initialization and dependency resolution.
- Expand end-to-end integration experiments.

### Phase IV — Application Compatibility

- Establish a controlled Xbox-targeted test environment.
- Investigate execution of increasingly complex applications.
- Identify missing platform behaviors through real application testing.
- Measure compatibility and performance through repeatable experiments.

The roadmap is a statement of research direction, not a claim that these milestones have been completed.

---

## 10. AI-Assisted Development and Contributions

AXIOM-1.3B is an important part of the project's development methodology.

The system assists with candidate implementation generation, technical exploration, and development iteration.

The project author retains responsibility for the research direction, architecture, specifications, integration decisions, and evaluation of implementation results.

For transparency, contributions should be understood in three categories:

**Project author**
- Established the research direction and overall objectives.
- Defined architectural requirements and implementation priorities.
- Developed specifications and testing expectations.
- Directed subsystem integration and project development.
- Evaluated implementation results and identified areas requiring further work.

**AXIOM-1.3B**
- Assisted in generating selected implementation candidates.
- Supported exploration of technical approaches.
- Assisted with translating specifications into code.
- Contributed to experimental development and documentation.

**Human review and validation**
- Reviewed generated implementations.
- Evaluated technical correctness and compatibility assumptions.
- Identified errors and incomplete behavior.
- Directed revisions and integration decisions.
- Retained responsibility for assessing experimental results.

The exact division of contributions varies by component and should be understood from the relevant implementation history.

---

## 11. Research Principles

The project follows several principles:

- Correctness is more important than implementation volume.
- Compilation does not establish behavioral correctness.
- Integration requires independent validation.
- Experimental results should be reproducible.
- Limitations should be documented rather than hidden.
- AI assistance should accelerate engineering, not replace technical evaluation.

The ultimate objective is to build a better understanding of the engineering requirements involved in Xbox software compatibility and emulation.

---

## 12. Closing

AXIOM began as an investigation into AI-assisted implementation and has expanded into a broader exploration of console compatibility engineering.

Its development now spans native runtime components, graphics infrastructure, memory experiments, platform-service reconstruction, and integration testing.

The project remains unfinished, but its direction is increasingly focused on a fundamental systems-engineering challenge:

**Reconstructing enough of a console's software environment to make applications designed for that environment execute correctly elsewhere.**

This repository is a record of that investigation.

