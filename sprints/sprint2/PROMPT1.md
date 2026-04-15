Sprint 2: build the core benchmark engine for v0.

Objective:
Implement the first usable benchmark engine binary for the portable benchmark PoC. This sprint should turn the Sprint 1 methodology decision into a real CLI tool that runs locally on the target Ubuntu x86_64 machine, emits machine-readable results, and prints a concise human-readable summary.

This is the engine only.
Do not work on hosted bootstrap, `curl | sh`, upload services, or a public reference database in this sprint.

Locked decisions from Sprint 1:

* v0 compute kernel: `bmm` (simple blocked FP64 matmul kernel)
* default compute problem size: `M=N=K=1536`
* default compute block size: `64`
* compute reporting modes:

  * `1core`
  * `allcore`
  * `allthread`
* compute timing rule:

  * warmup `3`
  * timed repeats `10`
  * each timed repeat adaptively loops until elapsed time >= `0.30s`
* primary compute point estimate:

  * median GFLOP/s
* diagnostic compute statistics to retain:

  * IQR
  * min
  * max
  * CV
  * raw per-run measurements

Sprint 2 scope:
Build a single CLI benchmark engine that:

1. detects basic host metadata
2. runs the locked compute benchmark in the three reporting modes
3. runs a simple sustained memory bandwidth benchmark
4. emits:

   * concise human-readable terminal summary
   * structured JSON result file
5. preserves raw per-run data inside the JSON output
6. is simple, local, deterministic, and easy to review

Out of scope:

* hosted bootstrap
* git clone runner polish
* result upload
* public comparison service
* broad cross-platform packaging
* Windows/macOS support
* GPU benchmarking
* NUMA tuning
* vendor math libraries
* full leaderboard/reference comparison logic

Implementation requirements

1. Binary / location
   Produce a benchmark engine binary and keep the repo layout clean and sprint-scoped.

Suggested structure:

* `sprints/sprint2/src/`
* `sprints/sprint2/results/`
* `sprints/sprint2/README.md`
* `docs/sprint-2-engine.md`
* build output under `build/sprint2/`

You may refine the layout if there is a better repo-local structure, but keep it obvious and reviewable.

2. Language / dependencies
   Prefer the same low-dependency approach as Sprint 1:

* C11
* OpenMP
* standard Linux interfaces
* no external BLAS
* no heavyweight runtime dependencies

3. Compute benchmark implementation
   Carry forward the locked `bmm` methodology from Sprint 1.

Required compute behavior:

* modes:

  * `1core`
  * `allcore`
  * `allthread`
* affinity must remain explicit and auditable
* each mode must record:

  * CPU IDs selected
  * thread count used
* timing/accounting must remain explicit and auditable
* preserve raw per-run values in JSON

Required compute output fields per mode:

* mode name
* threads used
* cpu_ids
* warmup count
* repeat count
* minimum timed duration
* problem size `m,n,k`
* block size
* per-run list including at least:

  * elapsed seconds
  * adaptive inner `iters`
  * `flops_total`
  * `gflops`
* derived summary including at least:

  * median_gflops
  * iqr_gflops
  * min_gflops
  * max_gflops
  * mean_gflops
  * cv_gflops

4. Memory benchmark implementation
   Implement a simple STREAM-like sustained memory bandwidth test for v0.

Requirements:

* use a clear streaming kernel, preferably triad-style
* user-facing metric should be GB/s
* methodology must be fixed and auditable
* working set must be large enough to avoid accidentally reporting cache bandwidth as “memory bandwidth”
* preserve raw per-run bandwidth measurements in JSON
* print a distilled memory result in the terminal summary

Memory benchmark design guidance:

* simple and explainable beats fancy
* use arrays large enough to stress main memory, not just LLC
* if LLC size can be detected cheaply, use it
* otherwise choose a conservative default working set that is clearly larger than cache on typical desktop systems
* clamp behavior so the tool does not allocate absurd amounts of memory on small machines
* allow CLI override of memory working-set size for experimentation, but keep a sensible default

Required memory output fields:

* kernel name
* effective working-set size
* warmup count
* repeat count
* minimum timed duration
* per-run list including at least:

  * elapsed seconds
  * bytes_moved
  * bandwidth_gbps
* derived summary including at least:

  * median_bandwidth_gbps
  * iqr_bandwidth_gbps
  * min_bandwidth_gbps
  * max_bandwidth_gbps
  * mean_bandwidth_gbps
  * cv_bandwidth_gbps

5. Host metadata collection
   Collect lightweight local metadata only.

At minimum include:

* tool version
* methodology version
* run timestamp
* hostname if easy to obtain
* OS/kernel string
* architecture
* CPU model name
* logical CPU count
* physical core count if determinable
* socket count if determinable
* page size
* total system memory if determinable
* governor / frequency policy state if readable
* compiler version used to build
* compiler flags used to build
* whether container/VM hints were detected if cheaply available

Important:
Collect metadata for identification/reporting only.
Do not invent or estimate “predicted performance” from `/proc/cpuinfo` MIPS/BogoMIPS-style fields.

6. CLI design
   Provide a clean CLI with sane defaults.

Required behavior:

* running with no arguments should perform a normal v0 benchmark run and print a summary
* optionally emit JSON to stdout or to a file path
* support mode selection if needed for development/testing
* support disabling compute-only or memory-only if useful
* support overriding memory working-set size
* support overriding output path

Minimum CLI features:

* `--json <path>` or equivalent
* `--stdout-json` or equivalent
* `--compute-only`
* `--memory-only`
* `--help`

Optional but useful:

* `--warmup`
* `--repeats`
* `--seconds`
* `--memory-bytes`
* `--m`
* `--n`
* `--k`
* `--block`

Keep the default path simple:
run benchmark -> print human summary -> optionally write JSON.

7. Human-readable terminal summary
   The terminal summary should be concise and immediately understandable.

It should include:

* host summary line
* compute results:

  * 1core median GFLOP/s
  * allcore median GFLOP/s
  * allthread median GFLOP/s
* memory result:

  * median GB/s
* note about where JSON/raw results were written if applicable
* caveat/warning lines if environment looks unstable or unusual

Do not dump full raw statistics to the terminal by default.
The terminal summary should be distilled.
The raw evidence belongs in JSON.

8. JSON schema
   Design a JSON result structure that is stable, inspectable, and future-friendly.

Required top-level sections:

* `tool`
* `methodology`
* `host`
* `compute`
* `memory`
* `warnings`
* `exit_status`

Suggested shape:

* `tool`

  * name
  * version
  * git commit if available
* `methodology`

  * methodology_version
  * compute_defaults
  * memory_defaults
* `host`

  * metadata fields
* `compute`

  * per-mode objects for `1core`, `allcore`, `allthread`
* `memory`

  * raw runs + summary
* `warnings`

  * list of strings or structured warning objects
* `exit_status`

  * success/failure state
  * partial-result state if applicable

Raw per-run data must be preserved inside the JSON.

9. Warnings / caveats
   Implement lightweight warnings where practical.

At minimum consider warning on:

* governor is not performance-oriented
* VM/container hints detected
* memory allocation had to be reduced/clamped
* affinity setting failed
* physical core count could not be determined cleanly
* benchmark completed with partial results only

Warnings should not normally abort the run.
Warn and continue where reasonable.

10. Failure / partial-result behavior
    The engine should fail cleanly and predictably.

Required behavior:

* invalid CLI arguments -> nonzero exit code with useful error
* inability to run compute benchmark -> report failure clearly
* inability to run memory benchmark -> report failure clearly
* if one section succeeds and one fails, preserve partial results if practical and make that explicit in JSON and terminal output

11. Validation requirements
    You must validate the engine on the target Ubuntu x86_64 host.

Required validation passes:

A. Build validation

* clean build from repo
* document exact build command
* capture compiler version and flags

B. Functional validation
Run at least:

1. default full run
2. compute-only run
3. memory-only run
4. one run that writes JSON to a file
5. one run that emits JSON to stdout if supported
6. `--help`

C. Result sanity validation
Confirm:

* compute results are produced for all three modes
* compute medians are broadly consistent with Sprint 1 ranges on the same host
* memory result is nontrivial and plausible for the host class
* raw runs appear in JSON
* summary statistics are internally consistent with raw values
* affinity CPU sets are present
* methodology version is present
* warnings populate when expected

D. Repeatability validation
Perform at least 3 default full benchmark runs on the target host and summarize:

* median variation for each compute mode across the 3 top-level runs
* median variation for memory bandwidth across the 3 top-level runs
* any obvious instability or surprising drift

This does not need to be exhaustive.
The goal is to prove the engine is stable enough for v0 and has not regressed from Sprint 1.

E. Audit validation
Independently verify from at least one JSON artifact that:

* compute GFLOP/s can be recomputed from recorded FLOP totals and elapsed seconds
* memory bandwidth can be recomputed from recorded bytes moved and elapsed seconds
* reported summary medians match the raw per-run lists

12. Reporting back to supervisor
    Your response at the end of Sprst include explicit evidence, not just a narrative.

Required artifacts to produce:

1. Engine source + build instructions

* complete source under sprint-scoped paths
* exact build command
* exact run command examples

2. README
   A concise `sprints/sprint2/README.md` covering:

* what the engine does
* how to build it
* how to run it
* CLI options
* where results are written

3. Engine design note
   Create `docs/sprint-2-engine.md` describing:

* engine architecture
* compute path
* memory path
* metadata collection
* warnings/failure behavior
* JSON schema summary
* known limitations

4. Validation report
   Create a markdown validation report that includes:

* target host summary
* build details
* commands run
* sample terminal summary output
* sample JSON excerpt
* repeatability observations across 3 full runs
* sanity/audit checks performed
* known caveats

5. Raw artifacts
   Preserve:

* JSON result files from validation runs
* any auxiliary raw CSV or logs if produced

6. Final supervisor summary
   End your report with an explicit decision block in exactly this shape:

Sprint 2 status:
Engine binary name:
Default run command:
JSON output path behavior:
Compute validation result:
Memory validation result:
Repeatability assessment:
Known caveats:
Recommendation for Sprint 3:

13. Acceptance criteria
    Sprint 2 is complete when all of the following are true:

* a working benchmark engine binary exists
* default run works on the target Ubuntu x86_64 host
* compute benchmark is implemented with the locked Sprint 1 methodology
* memory benchmark is implemented and produces plausible sustained bandwidth results
* terminal summary is concise and useful
* JSON output preserves raw runs plus derived summaries
* host metadata is captured
* warnings/failure behavior is reasonable
* at least 3 default full runs were executed for repeatability assessment
* validation artifacts and markdown reports are present
* the output is sufficient for the supervisor to decide whether to proceed to Sprint 3

14. Constraints

* do not work on hosted bootstrap
* do not work on public result comparison
* do not add network/upload logic
* do not add external math libraries
* do not turn this into an optimization contest
* keep the implementation boring, readable, and auditable
* prefer explicitness over cleverness
* preserve the Sprint 1 methodology discipline

15. Recommendation target for Sprint 3
    Assume Sprint 3 will focus on the thin runner/bootstrap layer and packaging path.
    Sprint 2 should therefore leave behind a clean engine that can later be wrapped by a simple `run.sh` or similar launcher without internal redesign.

Deliver the result as a decision-quality evidence package, not just code.
The supervisor should be able to read your artifacts, inspect the JSON, compare the reported results to Sprint 1 expectations, and confidently decide whether the engine is ready to move forward.

