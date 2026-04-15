Sprint 2 follow-up: close remaining weaknesses, harden the engine, and leave Sprint 3 a clean handoff.

Objective:
Perform one narrow hardening pass on the Sprint 2 engine. Do not expand scope. The goal is to address the known weak spots, tighten validation, and leave behind an engine that is cleanly ready for Sprint 3 runner/bootstrap work.

This is not a new sprint.
This is a bounded Sprint 2 closure pass.

Current assessment:

* Compute path is good enough.
* Engine architecture is acceptable for v0.
* JSON/raw evidence discipline is good.
* The main weakness is the memory benchmark path:

  * no explicit CPU affinity/pinning
  * less controlled than compute
  * weaker evidence than compute
* Secondary weakness:

  * validation/reporting needs one more pass with clearer evidence around the memory path and final engine readiness

Do not redesign the engine.
Do not add hosted bootstrap.
Do not add upload/network logic.
Do not add reference comparison logic.
Do not add new benchmark families.
Do not broaden platform support.

Required tasks

1. Add explicit affinity/pinning to the memory benchmark.
   Implement explicit CPU affinity behavior for the memory benchmark and make it auditable.

Requirements:

* define a fixed default thread-placement policy for memory
* record the exact CPU IDs used for the memory run in JSON
* record the thread count used for the memory run in JSON
* document whether memory uses:

  * all logical CPUs
  * all physical cores
  * or another fixed policy

Preferred default:

* use the same explicit CPU-selection discipline already established for compute
* if you choose allthread for memory by default, document why
* if you choose allcore for memory by default, document why
* whichever you choose, make it fixed, explicit, and auditable

Do not leave memory affinity implicit.

2. Tighten memory methodology reporting.
   The memory path must be as auditable as the compute path.

Ensure JSON for memory includes at minimum:

* kernel name
* thread count
* cpu_ids
* effective working_set_bytes
* warmup count
* repeat count
* minimum timed duration
* per-run list with:

  * elapsed seconds
  * adaptive inner iters
  * bytes_moved
  * bandwidth_gbps
* derived summary with:

  * median_bandwidth_gbps
  * iqr_bandwidth_gbps
  * min_bandwidth_gbps
  * max_bandwidth_gbps
  * mean_bandwidth_gbps
  * cv_bandwidth_gbps

3. Make the terminal summary explicitly identify memory methodology.
   The concise terminal summary should still stay short, but it should clearly show enough to avoid ambiguity.

At minimum ensure the summary includes:

* memory kernel name
* median memory bandwidth
* memory thread count or mode label
* warning lines if affinity failed or memory working set was clamped

Do not dump raw statistics by default.

4. Strengthen validation around the memory path.
   Re-run the required validation after implementing memory affinity.

Required validation reruns:

* default full run
* memory-only run
* one JSON-to-file run
* one audit check from a JSON artifact verifying:

  * memory bandwidth recomputes from bytes_moved / seconds
  * reported memory median matches the raw per-run list
* 3 default full runs for repeatability after the memory-affinity change

5. Update repeatability assessment after the hardening pass.
   Produce updated repeatability observations across 3 default full runs using the hardened engine.

Required summary:

* compute 1core variation across 3 runs
* compute allcore variation across 3 runs
* compute allthread variation across 3 runs
* memory variation across 3 runs
* compare briefly against the prior Sprint 2 observations
* state whether the memory path is now more controlled / more auditable / materially changed / unchanged

Do not run an open-ended experimental campaign.
Three default full runs are enough.

6. Update documentation so Sprint 3 has a clean handoff.
   Update the sprint artifacts so the next sprint can wrap the engine without guessing about internals.

You must update:

* `sprints/sprint2/README.md`
* `docs/sprint-2-engine.md`
* Sprint 2 validation report

The updated docs must clearly describe:

* final compute methodology
* final memory methodology
* thread-placement policy for compute
* thread-placement policy for memory
* JSON schema fields for both compute and memory
* warnings and caveats that Sprint 3 should preserve rather than hide

7. Add a short Sprint 3 handoff note.
   Create a short markdown note specifically for the supervisor and future worker that states what Sprint 3 can safely assume.

This handoff note must include:

* engine binary name
* default invocation
* JSON output behavior
* which parts of the engine are considered stable
* which caveats remain and should be surfaced by the future runner
* what Sprint 3 should not change inside the engine unless explicitly re-opening methodology

Call this file something obvious under `docs/`, for example:

* `docs/sprint-3-handoff.md`

Evidence and artifacts required

1. Updated engine source
   Preserve sprint-scoped source and build paths.

2. Updated validation artifacts
   Preserve new JSON artifacts from:

* default full run
* memory-only run
* 3 repeatability full runs

3. Updated validation report
   The validation report must include:

* commands run
* sample terminal summary
* sample JSON excerpt showing memory CPU IDs and thread count
* audit recomputation result for memory
* before/after note on the memory-affinity hardening change
* updated repeatability summary

4. Updated engine design note
   Must reflect the final memory-thread policy and JSON schema.

5. Sprint 3 handoff note
   Must be concise and practical.

Required final response format

End your report with this exact decision block:

Sprint 2 closure status:
Memory affinity policy:
Memory JSON audit result:
Updated repeatability assessment:
Docs updated:
Sprint 3 handoff note created:
Remaining caveats:
Recommendation:

Decision standard
The goal is not to perfect the benchmark.
The goal is to:

* close the obvious weakness
* make the memory path explicit and auditable
* refresh validation
* leave Sprint 3 a clean, stable engine to wrap

Constraints

* do not broaden scope
* do not add hosted bootstrap
* do not add result upload
* do not add new benchmark kernels
* do not redesign compute methodology
* do not turn this into an optimization exercise
* do not silently change defaults without documenting them

Completion criteria
This closure pass is complete when:

* memory affinity is explicit and auditable
* memory JSON contains CPU IDs and thread count
* validation has been rerun on the hardened engine
* memory audit recomputation is demonstrated from JSON
* docs have been updated to reflect the final engine behavior
* a Sprint 3 handoff note exists
* the supervisor can proceed to Sprint 3 without ambiguity about engine behavior or remaining caveats

