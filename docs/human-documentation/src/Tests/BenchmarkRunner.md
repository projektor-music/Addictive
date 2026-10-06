# BenchmarkRunner

The benchmark was built on 2026-10-06 after three lags (manual scaling, 100+ item menus, many-note playback) all turned out to be Debug-only and vanished in the Release VST3, so it is Release-only by design.

It is report-only: a pass/fail gate at a fixed slowdown (+25% was considered) was rejected because desktop timing noise would make it cry wolf and there is no CI to enforce it anyway.

It exists to measure engine headroom before buying any; the SIMD rewrite of the harmonic loop is deferred until these numbers show a problem.

Each case reports the voice limit the processor actually held, so a preset that silently failed to load shows up as 8 voices rather than as a cheap-looking result.
