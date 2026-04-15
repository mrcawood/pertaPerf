Sprint 1 is directionally good. Do one narrow closure pass so we can lock the v0 compute methodology with evidence and avoid overextending scope.

Objective:
Close Sprint 1 by stress-testing the current leading candidate (`bmm`) enough to justify selecting it as the v0 compute kernel, or overturning that decision if the evidence demands it.

Current status:

* The blocked matmul kernel is the provisional leader.
* The streaming FMA kernel appears weaker as a primary compute metric.
* The current timing approach looks reasonable.
* We do not want broad new work. This is a closure pass, not a new exploration phase.

Scope:
Keep this pass tightly focused on validating or rejecting `bmm` as the v0 compute kernel.

Primary tasks:

1. Run a `bmm` problem-size sensitivity sweep.
   Test at least:

* 1024
* 1536
* 2048

For each size, run the same three reporting modes:

* 1core
* allcore
* allthread

Use the existing warmup/repeat/min-duration methodology unless you discover a clear defect.

2. Run a `bmm` block-size sensitivity sweep.
   At minimum test:

* 32
* 64
* 96 or 128

You do not need to exhaustively search for an optimum. The purpose is to determine whether the chosen default is reasonably stable and not overly brittle.

3. Make the thread-placement behavior fully explicit.
   Record and report:

* exact CPU IDs used for `1core`
* exact CPU IDs used for `allcore`
* exact CPU IDs used for `allthread`

On this hybrid CPU, document clearly how `allcore` is defined and which representative logical CPU was chosen for each physical core.

4. Verify methodology accounting.
   Explicitly document:

* FLOP counting formula used for `bmm`
* how internal repeat/loop amplification is accounted for
* how GFLOP/s is derived from problem size, repeat count, and elapsed time

This needs to be auditable from the artifact, not implied.

5. Preserve and summarize the evidence.
   Keep raw per-run measurements.
   Add a distilled summary that makes it easy to decide:

* median GFLOP/s
* IQR
* min/max
* coefficient of variation
* any obvious anomalies

Artifacts required:

1. Updated raw measurement artifacts

* CSV or JSON is fine
* must include all new runs from the size and block sweeps

2. Closure note in markdown
   Create a short markdown document that answers:

* Does `bmm` remain the recommended v0 compute kernel?
* What fixed default problem size is recommended?
* What fixed default block size is recommended?
* Are results acceptably stable across 1core / allcore / allthread?
* What caveats remain?

3. Methodology appendix
   Add a concise section or separate note showing:

* CPU topology summary
* affinity selections / CPU sets used
* compiler version
* compiler flags
* governor / EPP state
* FLOP accounting and timing derivation

4. Final recommendation summary
   End with an explicit decision block in this exact shape:

Recommended v0 compute kernel:
Recommended default problem size:
Recommended default block size:
Recommended timing rule:
Recommended user-facing metric:
Remaining caveats:

Constraints:

* Do not build the full benchmark engine.
* Do not add hosted bootstrap.
* Do not add upload logic.
* Do not introduce external math libraries.
* Do not turn this into a broad optimization exercise.
* Do not spend time rescuing the FMA kernel unless you uncover something that directly affects the `bmm` decision.
* Do not change system governor/power settings unless explicitly instructed; recording them is sufficient.

Optional only if near-zero cost:

* Add a naive GEMM control only if it is trivial and helps clarify whether blocking is essential for stability or interpretability.
* This is strictly optional and lower priority than the `bmm` size/block sweep.

Decision standard:
The goal is not to find the absolute fastest number.
The goal is to choose a v0 compute kernel and default parameters that are:

* simple
* explainable
* repeatable
* portable
* useful across 1core / allcore / allthread modes

Completion criteria:
This closure pass is complete when:

* `bmm` has been tested across the requested problem sizes
* `bmm` has been tested across the requested block sizes
* CPU-set selections are explicitly documented
* FLOP/timing accounting is explicit and auditable
* a final recommendation is made with evidence

Deliver the result as if it is the final evidence package needed for the supervisor to either:

* lock Sprint 1 and proceed to Sprint 2
  or
* reject `bmm` and revisit methodology

