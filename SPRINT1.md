You are implementing Sprint 1 for the portable benchmark PoC.

Objective:
Determine the best v0 compute kernel and timing methodology by building and testing small prototype kernels on a real Ubuntu x86_64 target machine.

Context:
- This project is a portable sanity benchmark, not a standards-grade suite.
- v0 scope is intentionally narrow.
- We want three reported modes eventually: 1 core, all-core, all-thread.
- Reported user-facing metrics should be simple and interpretable.
- Raw statistics should be preserved in artifacts, but user-facing output will be distilled.
- Avoid external BLAS or heavyweight dependencies.
- All future implementation work will happen in Cursor, so keep artifacts clean and easy to review.

Tasks:
1. Implement at least two simple prototype compute kernels:
   - dense floating-point FMA/vector-loop style kernel
   - simple blocked floating-point matrix multiply kernel
   - optional naive GEMM only if useful as a control
2. Build and run them on the target Ubuntu x86_64 machine.
3. Measure each kernel in three modes:
   - 1 core
   - all-core (physical-core thread count)
   - all-thread (logical CPU thread count)
4. Use repeated timed runs with warmup.
5. Capture raw measurement data in JSON or CSV.
6. Write a short methodology note comparing the kernels.
7. Recommend:
   - the v0 compute kernel
   - the timing/repetition rule
   - the user-facing metric to report

Constraints:
- Do not build the full benchmark engine.
- Do not add hosted bootstrap.
- Do not add result upload.
- Do not introduce external math libraries.
- Prefer simple, portable, readable code.
- Optimize only enough to make the comparison meaningful.

Decision criteria:
Choose the kernel that best balances:
- simplicity
- portability
- interpretability
- repeatability/stability
- suitability for 1-core, all-core, and all-thread reporting
- future extensibility

Deliverables:
- prototype source files
- build/run instructions
- raw measurement artifact(s)
- methodology note in markdown
- explicit final recommendation

Important:
Do not choose based on opinion alone. Use observed results from the target machine.
You are implementing Sprint 1 for the portable benchmark PoC.

Objective:
Determine the best v0 compute kernel and timing methodology by building and testing small prototype kernels on a real Ubuntu x86_64 target machine.

Context:
- This project is a portable sanity benchmark, not a standards-grade suite.
- v0 scope is intentionally narrow.
- We want three reported modes eventually: 1 core, all-core, all-thread.
- Reported user-facing metrics should be simple and interpretable.
- Raw statistics should be preserved in artifacts, but user-facing output will be distilled.
- Avoid external BLAS or heavyweight dependencies.
- All future implementation work will happen in Cursor, so keep artifacts clean and easy to review.

Tasks:
1. Implement at least two simple prototype compute kernels:
   - dense floating-point FMA/vector-loop style kernel
   - simple blocked floating-point matrix multiply kernel
   - optional naive GEMM only if useful as a control
2. Build and run them on the target Ubuntu x86_64 machine.
3. Measure each kernel in three modes:
   - 1 core
   - all-core (physical-core thread count)
   - all-thread (logical CPU thread count)
4. Use repeated timed runs with warmup.
5. Capture raw measurement data in JSON or CSV.
6. Write a short methodology note comparing the kernels.
7. Recommend:
   - the v0 compute kernel
   - the timing/repetition rule
   - the user-facing metric to report

Constraints:
- Do not build the full benchmark engine.
- Do not add hosted bootstrap.
- Do not add result upload.
- Do not introduce external math libraries.
- Prefer simple, portable, readable code.
- Optimize only enough to make the comparison meaningful.

Decision criteria:
Choose the kernel that best balances:
- simplicity
- portability
- interpretability
- repeatability/stability
- suitability for 1-core, all-core, and all-thread reporting
- future extensibility

Deliverables:
- prototype source files
- build/run instructions
- raw measurement artifact(s)
- methodology note in markdown
- explicit final recommendation

Important:
Do not choose based on opinion alone. Use observed results from the target machine.