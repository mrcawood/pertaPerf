Sprint 3: build the thin runner/bootstrap layer around the stable v0 engine.

Objective:
Implement the first usable PoC runner/bootstrap experience for the portable benchmark. Sprint 3 should make the tool easy to obtain and easy to run from a fresh clone, while preserving the locked Sprint 2 engine behavior and methodology.

This sprint is about wrapping the engine cleanly.
It is not about changing benchmark methodology.

Locked baseline from prior sprints:

* Sprint 1 compute methodology is locked.
* Sprint 2 engine is considered stable enough to wrap.
* Do not reopen:

  * compute kernel choice
  * compute timing rules
  * memory methodology
  * JSON schema shape, except for strictly additive wrapper metadata if needed
* The runner must preserve engine warnings and caveats rather than hide them.

Scope:
Build a thin repo-local runner/bootstrap path so a user can do something like:

```bash
git clone <repo>
cd <repo>
./run.sh
```

and get:

* build/bootstrap as needed
* benchmark execution with sane defaults
* concise user-facing output
* JSON artifact written to a predictable location

Primary goal:
A clean v0 PoC path that demonstrates the intended user experience without requiring hosted `curl | sh`.

Out of scope:

* hosted bootstrap
* domain hosting
* upload/network logic
* public result comparison
* changing the benchmark engine internals unless strictly required to support the runner
* adding new benchmark kernels
* cross-platform packaging beyond what is needed for Ubuntu x86_64 proof of concept
* Windows/macOS support
* installer frameworks
* package manager publication

Required design constraints:

* keep the runner thin
* keep responsibilities separate
* treat the engine as the source of truth for benchmark logic
* do not duplicate benchmark logic in shell scripts
* shell/bootstrap layer should only:

  * validate environment
  * build or locate the engine binary
  * invoke it with sensible defaults
  * manage output locations
  * surface status/errors clearly

Implementation requirements

1. Runner entrypoint
   Create a top-level repo-local entrypoint for the PoC.

Required:

* `./run.sh`

Responsibilities of `run.sh`:

* verify it is running on a supported-enough environment for the PoC
* locate or build the engine binary
* create a predictable results directory if needed
* invoke the engine with default behavior when no extra flags are passed
* optionally pass through supported user arguments to the engine
* print a short, friendly wrapper-level status message before and after execution
* not interfere with the engine’s own summary/warnings

The runner must remain thin.
Do not move benchmark logic into `run.sh`.

2. Supported environment handling
   For v0 PoC, support should be practical and narrow.

Required initial support target:

* Linux
* Ubuntu x86_64 target machine
* repo-local build path via existing project build system

The runner should perform lightweight checks for:

* OS type
* architecture
* presence of required build tools if build is needed
* presence of OpenMP-capable compiler path used by the project
* writable results directory

If the environment is unsupported or obviously missing prerequisites, fail clearly and tell the user what is missing.

Do not over-engineer distro detection.
Best-effort checks are enough.

3. Build/bootstrap behavior
   The runner must support this flow:

* if engine binary already exists and is usable, run it
* otherwise build it
* if build fails, surface the failure clearly and stop

Required behavior:

* prefer deterministic repo-local build command
* do not silently rebuild over and over if not needed
* tell the user whether the engine was:

  * reused
  * built successfully
  * failed to build

Use the stable Sprint 2 engine build path and do not invent a second build system.

4. Output/artifact behavior
   The runner should make results easy to find.

Required:

* choose a predictable default JSON output location
* create the output directory if needed
* print the JSON artifact path at the end

Suggested default pattern:

* `results/latest.json`
  or
* `results/<timestamp>.json` plus optionally update `results/latest.json`

Choose one clean convention and document it.
If you create both timestamped and latest aliases, document that clearly.

The runner may also preserve stdout/stderr logs if useful, but keep this minimal.

5. CLI behavior for the runner
   The runner should be simple.

Required behavior:

* `./run.sh` with no arguments performs a normal default run
* `./run.sh --help` explains runner usage
* `./run.sh --compute-only` passes through appropriately
* `./run.sh --memory-only` passes through appropriately
* `./run.sh --json <path>` or equivalent should allow explicit artifact destination
* unknown flags should fail clearly

The runner may either:

* pass known flags through explicitly
  or
* forward most arguments after light validation

But the behavior must be documented and predictable.

6. Preserve engine boundaries
   The engine remains authoritative for:

* benchmark execution
* benchmark summary
* JSON benchmark payload
* warnings/caveats about governor, affinity, clamping, partial results, etc.

The runner may add minimal wrapper metadata only if necessary, but must not distort or suppress engine output.

Specifically:

* do not rewrite the engine’s summary into a different “marketing” summary
* do not hide warnings
* do not invent a second JSON result format unless there is a strong reason

If wrapper metadata is added, keep it strictly additive and clearly separated.

7. User experience
   The goal is a clean first-run PoC, not a complex installer.

Desired user experience:

* clone repo
* run one script
* see what is happening
* get benchmark summary
* know where the JSON result was written

The wrapper messages should be brief and useful, for example:

* checking environment
* building engine
* running benchmark
* writing results

Do not spam the terminal.
Do not print giant banners.
Do not duplicate the engine’s raw stats.

8. Documentation
   Update docs so an external reviewer can understand the PoC path quickly.

Required doc updates:

* top-level README section or equivalent explaining the PoC run path
* `sprints/sprint3/README.md`
* `docs/sprint-3-runner.md`

The docs must clearly explain:

* what Sprint 3 adds
* how `run.sh` works
* how the runner interacts with the engine
* supported environment assumptions
* build behavior
* output artifact location behavior
* supported runner CLI options
* known limitations

9. Repo structure
   Keep Sprint 3 artifacts organized and obvious.

Suggested structure:

* `run.sh`
* `sprints/sprint3/`

  * `README.md`
  * validation artifacts / notes if needed
* `docs/sprint-3-runner.md`
* any helper scripts under a clearly named repo-local path if needed

If helper scripts are added, keep them minimal and clearly named.

10. Validation requirements
    You must validate the full PoC path on the target Ubuntu x86_64 host.

Required validation passes:

A. Fresh-path validation
Simulate the normal PoC path as closely as practical:

* from repo root
* invoke `./run.sh`
* confirm it builds or reuses the engine correctly
* confirm benchmark runs successfully
* confirm JSON artifact lands in the documented location

B. Reuse-path validation
Run `./run.sh` again after the engine already exists.
Confirm:

* it does not unnecessarily rebuild
* it reuses the engine cleanly
* it still writes a result artifact correctly

C. Help/CLI validation
Run and document:

* `./run.sh --help`
* `./run.sh --compute-only`
* `./run.sh --memory-only`
* one explicit JSON path override if supported

D. Failure-path validation
Test at least one controlled failure scenario.
Examples:

* invalid runner argument
* temporarily unavailable output path
* intentionally missing engine binary before build
* build failure simulation if practical and safe

Show that the runner fails clearly and predictably.

E. Output validation
Confirm:

* the engine summary still appears
* warnings still appear
* the JSON artifact is valid and usable
* the documented output path behavior matches reality

F. Boundary validation
Demonstrate clearly that:

* the runner is thin
* the benchmark logic still lives in the engine
* the runner is not duplicating benchmark calculations

11. Reporting back to supervisor
    Your final Sprint 3 response must be evidence-heavy and practical.

Required artifacts:

1. Runner implementation

* `run.sh`
* any minimal helper scripts if used

2. Documentation

* updated top-level usage guidance if applicable
* `sprints/sprint3/README.md`
* `docs/sprint-3-runner.md`

3. Validation report
   Create a Sprint 3 validation report in markdown that includes:

* target host summary
* exact commands run
* fresh-path behavior observed
* reuse-path behavior observed
* help/CLI behavior observed
* failure-path behavior observed
* output artifact behavior observed
* sample terminal output
* sample JSON artifact location/result
* known caveats
* explicit confirmation that engine methodology/schema were not reopened

4. Validation artifacts
   Preserve:

* at least one JSON artifact from fresh-path validation
* at least one JSON artifact from reuse-path validation
* any logs or small helper outputs needed to support the validation report

5. Final supervisor summary
   End your report with this exact decision block:

Sprint 3 status:
Runner entrypoint:
Default user flow:
Build/reuse behavior:
Default JSON artifact behavior:
CLI validation result:
Failure-path validation result:
Engine boundary preserved:
Known caveats:
Recommendation for next step:

12. Acceptance criteria
    Sprint 3 is complete when all of the following are true:

* `run.sh` exists and works on the target Ubuntu x86_64 host
* a user can run the PoC from a fresh repo checkout path using the documented flow
* the runner builds or reuses the engine correctly
* the runner writes results to a predictable documented location
* the runner preserves the engine summary and warnings
* the runner remains thin and does not duplicate benchmark logic
* runner CLI/help behavior is documented and validated
* at least one failure path has been tested and documented
* Sprint 3 docs and validation report are present
* the supervisor can clearly evaluate whether the PoC run experience is good enough

13. Constraints

* do not reopen compute methodology
* do not reopen memory methodology
* do not redesign the engine JSON schema unless strictly additive
* do not add hosted bootstrap
* do not add networking/upload
* do not broaden platform support beyond what is needed for the PoC
* do not turn the runner into a second application layer
* keep implementation boring, explicit, and reviewable

14. Decision standard
    The goal of Sprint 3 is not packaging perfection.
    The goal is to prove:

* the benchmark can be obtained via clone
* built or reused simply
* run from one obvious command
* and produce predictable artifacts

This sprint succeeds if the supervisor can look at the repo and say:
“Yes, this is now a credible portable benchmark PoC with a clean local entrypoint.”

Proceed in this order:

1. implement thin runner
2. validate fresh-path
3. validate reuse-path
4. validate help/CLI/failure-path
5. update docs
6. produce final evidence package

