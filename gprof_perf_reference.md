# gprof and perf: reusable Linux command reference

Replace `program.c` with your source file(s), and replace the example argument `3` with your program's actual arguments. Remove `3` if there are no arguments. Keep your project's normal optimization, include, and library flags; the compiler commands below are single-command examples. `-pthread` is for pthread programs; `-lm` links the math library.

## Choose the tool

| Tool | Main purpose |
|---|---|
| gprof | Function-level sampled CPU time and call relationships; prefer sequential versions for this workflow |
| perf stat | Count supported events over the complete program |
| perf record + report | Sample where CPU execution or other selected events occur; preferred for pthread profiling |
| Your own timer | Measure elapsed time of a specific function or phase |

## 1. gprof: compile, run, inspect

```bash
# -pg is needed at BOTH compilation and linking.
# This command performs both stages.
gcc -O2 -g -pg program.c -o program-gprof -pthread -lm

# Run normally and let it finish; produces gmon.out.
./program-gprof 3

# Save a report before running another instrumented program.
gprof ./program-gprof gmon.out > gprof-report.txt
less gprof-report.txt
```

Look at `% time` (sampled CPU-time share), `self seconds` (function itself), and `calls`. Small sample counts make short-function estimates unreliable. Compare absolute times as well as percentages. Optimization may inline functions, changing attribution. Instrumentation adds overhead; use a normal build for final timing comparisons. Traditional gprof is not a reliable general-purpose pthread profiler; use perf for the parallel labs.

For a Makefile with separate compilation and linking steps, append `-pg` to both the compilation flags and the flags actually used in the link recipes, for example:

```makefile
CFLAGS += -pg
LDFLAGS += -pg
```

Then rebuild from clean objects. Remove both additions and rebuild again before using perf:

```bash
make clean
make
```

Use this clean recipe only if the project provides it. Do not use old gmon.out data with a different or rebuilt executable.

## 2. perf: normal optimized build

```bash
# Keep debug information; do not add -pg.
gcc -O2 -g program.c -o program -pthread -lm
```

For an existing project, keep its build system, add `-g` if absent, and rebuild without `-pg`. Replace `./program` below with the resulting executable, such as `./a.out`.

## 3. perf stat: overall counters

### Software events: start here in your VirtualBox VM

```bash
perf stat -r 5 -e task-clock,page-faults,context-switches,cpu-migrations -- ./program 3
```

`-r 5` repeats the entire program five times and summarizes results. `task-clock` is CPU time across monitored threads; page faults involve page mapping/availability; context switches are scheduling switches; migrations are movements between CPUs. Task-clock can exceed wall time when several threads execute simultaneously.

### Hardware events: use a machine/VM that exposes a PMU

```bash
# CPU execution
perf stat -r 5 -e cycles:u,instructions:u -- ./program 3

# Generic cache counters (meaning depends on the CPU)
perf stat -r 5 -e cache-references:u,cache-misses:u -- ./program 3

# L1 data-cache load counters, if supported
perf stat -r 5 -e L1-dcache-loads:u,L1-dcache-load-misses:u -- ./program 3

# Last-level cache load counters, if supported
perf stat -r 5 -e LLC-loads:u,LLC-load-misses:u -- ./program 3

# Save statistics to a text file using -o
perf stat -r 5 -e cycles:u,instructions:u -o perf-stat.txt -- ./program 3
```

`-e` chooses events; `:u` restricts events to user space; `--` separates perf options from your executable and its arguments. Count small event sets separately to reduce counter multiplexing. IPC = instructions / cycles; it is a diagnostic, not a substitute for elapsed time. Generic cache-misses is not necessarily L1 misses. Lower L1 misses need not imply fewer accesses to RAM because lower cache levels may already serve them.

## 4. perf record and report: find hotspots

### Software sampling: suitable for your current VM

```bash
perf record -e cpu-clock:u -F 99 -o program.perf.data -- ./program 3
perf report -i program.perf.data

# Plain-text report you can save
perf report --stdio -i program.perf.data > perf-report.txt
less perf-report.txt
```

### Hardware sampling: when cycles is supported

```bash
perf record -e cycles:u -F 99 -o program.perf.data -- ./program 3
perf report -i program.perf.data
```

Choose one recording command; rerunning with the same output name replaces the active recording. Keep the corresponding executable unchanged while inspecting it. `-F 99` requests about 99 samples per second per active monitored execution context; sampling counts and overhead vary. Press `q` to leave the interactive report or less.

High overhead percentages identify where the selected sampled event is concentrated. With CPU-clock sampling, percentages reflect sampled CPU time, not the elapsed time of each program phase. For pthread programs, several threads' CPU times are accumulated. Inlining can move work under callers such as main.

## 5. Permissions and unsupported events

```bash
cat /proc/sys/kernel/perf_event_paranoid
perf list
```

For your own Linux VM, if the paranoid value exceeds 2, temporarily allow profiling your own user-space execution:

```bash
sudo sysctl kernel.perf_event_paranoid=2
```

Then retry explicit user-space sampling/counters such as `cpu-clock:u` or `cycles:u`. Settings normally reset on reboot unless configured persistently. This does not expose missing hardware: `<not supported>` can mean the hypervisor does not expose the requested PMU event. `perf list` is a discovery aid, not proof that an event can actually be collected. Do not change managed course-machine settings without authorization.

## Interpretation reminders

- All the command examples profile the WHOLE executable, including initialization, output checking, resets, and all timed implementations. They do not automatically isolate one function.
- Use your function/phase timer for elapsed-time speedups. Keep profiling and benchmark runs separate when profiling overhead matters.
- Use the same input, build flags, and machine for comparisons; repeat runs. Avoid swapping during memory-intensive experiments.
- For Lab 2, use `./a.out 3` as the executable plus arguments. Its first sequential run may include first-touch page allocation; whole-program page-fault totals do not distinguish individual phases.
- Software events can locate hotspots and count faults, but cannot directly measure cache misses or establish false sharing.

## Documentation

- GNU gprof compilation: https://sourceware.org/binutils/docs/gprof/Compiling.html
- GNU gprof flat profile: https://sourceware.org/binutils/docs/gprof/Flat-Profile.html
- perf stat: https://man7.org/linux/man-pages/man1/perf-stat.1.html
- perf record: https://man7.org/linux/man-pages/man1/perf-record.1.html
- perf report: https://man7.org/linux/man-pages/man1/perf-report.1.html
- Linux perf permissions: https://www.kernel.org/doc/html/latest/admin-guide/perf-security.html
