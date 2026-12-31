# CineForge

**A C++-native, code-driven cinematic generation engine.**

CineForge turns authored C++ programs into cinematic scenes and rendered video. It is designed primarily for AI-written code: an AI writes a program, the engine executes it, and the result is a finished audiovisual output.

The long-term visual target is feature-film quality beyond today's leading animated films, with high performance as a core engineering goal.

## Design

CineForge is governed by a small set of strict principles. See [DESIGN.md](DESIGN.md).

- Consistency over local convenience.
- Minimal core over feature accumulation.
- State-of-the-art methods over legacy defaults.
- First-principles engineering where it creates a real advantage.
- Visual fidelity as the primary product measure.

## Project Scope

CineForge is an engine and execution toolchain, not a 3D content-creation application. It has no built-in AI service, node editor, or general-purpose GUI workflow. Programs are the interface.

The engine owns scene execution, rendering, simulation, composition, and final output. Each subsystem must have a clear boundary and a measurable reason to exist.

## Language

The engine and its user-facing program interface are written in C++.

## Status

Early development. Architecture and implementation will evolve, while the principles in [DESIGN.md](DESIGN.md) remain the project's governing constraints.

## License

Apache License 2.0. See [LICENSE](LICENSE).
