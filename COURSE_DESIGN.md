# Course design

## Outcome

The learner can take a timing requirement, build a latency budget, find the dominant sources of delay and jitter, remove the ones under software control, measure the result under realistic load, and write down what remains uncertain.

Reading alone does not complete a unit. Each unit ends with a checkpoint that requires a working program, a measurement, and an explanation of the gap between prediction and result.

## Audience

Software engineers who can read C or C++ and use a Linux command line. The course assumes familiarity with threads and basic operating-system ideas such as virtual memory, but it defines those ideas again when they become the bottleneck. No prior real-time kernel experience is required.

The portable labs use C11 and Python 3. Kernel labs state their Linux version and hardware assumptions. A virtual machine is acceptable for reading and for the model labs, but not for claims about worst-case latency on physical hardware.

## Method

This is an illustrated textbook with a lab for each major mechanism. It is written to be read in order. Each unit inherits a concrete unresolved problem from the previous unit, solves part of it, measures the change, and names the limit that remains.

Each lesson follows a causal path:

1. A program or decision fails in a specific way.
2. The reader tries the simplest plausible fix.
3. The fix exposes a mechanism or a new limit.
4. The lesson explains the mechanism with a figure or a worked calculation.
5. A lab tests the explanation rather than a separate toy problem.
6. The interpretation separates what was observed from what is guaranteed by the platform.

The prose avoids both compressed lecture notes and exhaustive hardware catalogs. A mechanism is introduced only when the current example needs it. A term is defined at its first useful appearance, with a plain-language meaning, the precise technical distinction, and an example.

## Three layers

Every major topic has three layers:

- **Core model:** the idea every reader needs to reason about the deadline.
- **Implementation and measurement:** a runnable experiment that tests the model.
- **Optional internals:** kernel or hardware detail for readers building tools, drivers, or specialized systems.

Optional material is marked as such. It is not required to follow the main argument.

## Figures

Original SVG diagrams carry spatial relationships, data flow, and timelines. Each figure is introduced before it appears, explained in the caption, and referred to when the lesson draws a conclusion. Captions name the assumptions and units. A figure must do part of the reasoning; it is not decoration.

## Labs

Labs follow **predict → implement → check correctness → measure → explain → revise**.

Keep an experiment note with:

- machine model, CPU topology, and available cores;
- operating system and kernel version;
- compiler, flags, and library versions;
- input size, data layout, and arrival pattern;
- warm-up, sample count, and timing boundary;
- correctness check and raw output;
- median, tail, and variability, not only the best run.

Do not invent results. If a lab cannot run on the current machine, say so and use the model or the reasoning exercise instead. A result from one laptop is evidence about that laptop, not a hardware guarantee.

## Measurement honesty

The course separates four claims:

- **Documented guarantee:** stated by a language standard, kernel document, or hardware manual.
- **Observed on this machine:** measured with the recorded configuration.
- **Model:** a simplified prediction with named assumptions.
- **Folklore:** a common recommendation that still needs a test in context.

Lessons label which kind of claim they are making. "This reduced my p99.9" is not the same sentence as "this bounds worst-case latency."

## Source policy

Explain the strongest ideas from primary documentation, papers, books, and working code in original prose and original figures. Cite sources near the claims they support, with a short note describing what the source was used for. Do not reproduce textbook passages, figures, or exercise sequences.

For each unit, compare at least two treatments when they exist: an accessible explanation, a primary standard or paper, and a practical implementation or measurement guide. Use each for what it explains best. Recheck kernel- and vendor-specific claims against current documentation. A clear but inaccurate simplification must be corrected; a rigorous but opaque treatment should be translated into a worked example.

## Completion gate

A unit is ready when it has:

- prerequisites and a concrete opening failure;
- explanations of each new mechanism;
- purposeful figures with captions;
- a runnable lab with a correctness check;
- an interpretation guide and a statement of limits;
- self-check questions with answers;
- source notes and a link to the next unit's problem.

A curriculum entry is a plan, not a finished lesson.

## Relationship to Compute Premier

[Compute Premier](https://github.com/neucine/compute-premier) teaches throughput-oriented performance reasoning across CPUs, GPUs, and distributed systems. This course asks a different question: can the system finish the useful task before a fixed time, every time? Some mechanisms overlap, especially caches, coherence, and profiling. The examples, budgets, and failure modes are different, so the courses are complements rather than replacements.
