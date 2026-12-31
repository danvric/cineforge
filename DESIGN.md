# Design Philosophy

These principles are the highest-level technical constraints of CineForge. Architecture, dependencies, APIs, implementation choices, and contributions must remain consistent with them.

## 1. Consistency

The system must feel like one deliberately designed engine.

- Use consistent naming, formatting, ownership, error handling, and API conventions.
- Keep module boundaries explicit and stable.
- Prefer one coherent solution over several overlapping ways to do the same thing.
- Shared concepts must have one authoritative representation.
- A local improvement must not introduce system-wide inconsistency.

## 2. Minimalism

CineForge must remain small in concept and deliberate in scope.

- Every subsystem must solve a necessary problem.
- Every abstraction must pay for its complexity.
- Avoid speculative features, duplicate systems, configuration sprawl, and unnecessary dependencies.
- Keep the core focused; specialized capabilities belong in clearly separated modules when they justify their existence.
- Do not add a feature merely because other engines have it.

Minimalism means the smallest architecture that can achieve the required result, not the fewest lines of code.

## 3. State of the Art

Choose technology by capability, evidence, and long-term direction.

- Prefer modern algorithms, GPU architectures, rendering methods, and media technologies.
- Evaluate current standards and research before committing to an implementation.
- Legacy technology may be used only when it remains the strongest practical choice for a clearly defined requirement.
- Do not confuse popularity, familiarity, or age with technical quality.
- Record important technology decisions and the reasons behind them.

"Latest" does not automatically mean "best": choices must be technically justified and maintainable.

## 4. First-Principles Engineering

Build critical technology when doing so creates meaningful control or an advantage.

- Own the architecture and critical algorithms of the rendering and media pipeline.
- Develop specialized systems where general-purpose tools impose meaningful limits.
- Reuse external standards, formats, and well-engineered components when they are the rational foundation.
- Never rewrite a mature component solely to claim that it is self-made.
- Any replacement for an established technology must demonstrate a measurable advantage in quality, performance, control, or simplicity.

The goal is a better engine, not a larger collection of home-grown code.

## 5. Visual Excellence

Visual quality is the defining output of CineForge.

- Target feature-film-level imagery, with a long-term ambition to exceed the visual quality of today's leading animated films.
- Treat lighting, materials, geometry, motion, composition, and temporal stability as parts of one image-making system.
- Prioritize physically grounded results where they improve perception, while allowing deliberate artistic control.
- Evaluate output using repeatable scenes, image comparisons, and objective measurements.
- Never declare visual quality achieved based only on technical feature checklists.

## 6. Performance

Performance is an architectural concern from the beginning.

- Avoid unnecessary work, copies, synchronization, allocations, and memory movement.
- Design data flow and resource ownership deliberately.
- Use profiling and representative workloads to guide optimization.
- Preserve image quality while improving throughput and latency.
- Keep performance decisions measurable rather than speculative.

Early development may prioritize a correct end-to-end result, but must avoid architectural choices that needlessly block future performance.

## 7. Code Is the Interface

CineForge is a code-driven engine and toolchain.

- C++ programs define scenes, behavior, and production logic.
- The engine executes those programs and produces final video.
- AI systems interact by writing and running code.
- The project does not include an AI API, visual node editor, or Blender-style general-purpose GUI.
- The public C++ interface should be expressive, deterministic where practical, composable, and documented.

## 8. Focus and Scope

Every component must serve the central pipeline: program → scene → image sequence → final audiovisual output.

A proposed feature or dependency must answer three questions:

1. Which essential part of this pipeline does it serve?
2. Why is this the simplest sound design?
3. What evidence shows that it improves quality, capability, or performance?

If these questions have no strong answers, the feature does not belong in the core.

## Engineering Decision Rule

When choices conflict, use this priority:

1. Correctness and visual integrity.
2. Architectural consistency and simplicity.
3. Image quality and creative control.
4. Performance and resource efficiency.
5. Convenience.

Convenience alone never justifies architectural debt.

These principles are intentionally stable. Implementation details may change as technology advances; the governing philosophy should change only through a deliberate project-wide decision.
