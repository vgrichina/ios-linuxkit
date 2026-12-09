# mmap with looping threads — 2026-12-09

## Scope

`tests/arm64/compat/mmap-busy-threads.c` maps and unmaps 64 pages while four threads loop without system calls, and fails when that takes more than 3 s. `tests/arm64/compat/timer-after-chained-blocks.c` (from #16) runs three `mprotect` calls while one thread loops. Four macOS CLI builds, each with the macOS SDK `posix_spawn` build fix, which the macOS CLI needs to compile:

- `master`: `d23ae89c`.
- writer wait: `master` plus the `task_run_current` / `__write_wrlock` change only.
- #16: the three commits of #16 (`721e06a9`, `38c660df`, `7cdc3b7d`).
- #16 plus writer wait: branch `mem-lock-writer-wait`.

## Host and measurement

- Apple M1 Mac, macOS 14 (Darwin 23.6.0), Xcode 16.2 (macOS 15.2 SDK), macOS CLI release build.
- Alpine 3.24.2 aarch64 minirootfs imported with `tools/fakefsify`.
- Fixtures built with `zig cc -target aarch64-linux-musl -static -O0 -pthread` (zig 0.13.0), as `run.sh` builds them at `-O0`.
- Three runs per row, one emulator per run, killed at 40 s. Other work ran on the Mac at the same time.

## Results

| Build | `mmap-busy-threads` | `timer-after-chained-blocks` |
|---|---|---|
| `master` | FAIL: 20.0, 30.1, 32.2 s | FAIL: 9.9, 9.9, 9.9 s |
| writer wait | FAIL: 12.6, 17.2, 20.0 s | PASS: 0.19, 0.15, 0.19 s |
| #16 | FAIL: 12.4, 17.4, 20.0 s | PASS: 0.39, 0.48, 0.24 s |
| #16 plus writer wait | PASS: 0.23, 0.04, 0.03 s | PASS: 0.15, 0.14, 0.13 s |

Times are the fixture's own figure for a failure and the wall time of the emulator for a pass.

A Go program that hung in the same way before these changes was not rerun.
