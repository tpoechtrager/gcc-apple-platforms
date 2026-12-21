# macho-emu

macho-emu runs Mach-O command-line programs on Linux and [macOS](#running-on-macos). We use it to  
test the Darwin port of GCC. If GCC miscompiles a loop on armv7, you can run the test case on  
an x86_64 PC, compile it again with Clang and compare the results. You don't need an iPhone.

[Unicorn](https://www.unicorn-engine.org/) emulates the CPU by default. On a Linux machine with a  
compatible CPU, you can also [run the same binary natively](#native-mode).

macho-emu has its own Mach-O loader and a small C library. The runtime implements enough of  
libSystem to run Apple's compiler and linker, `clang` and `ld` (ld-prime), from Xcode and the  
Command Line Tools. On Linux, the host CPU runs them natively, without emulation, if the binary has  
a slice for the host's architecture:

- An x86_64 PC runs the x86_64 slice.
- An arm64 host, such as a board, a server or an Android phone with a Linux chroot, runs the arm64  
  slice if its CPU has the instructions that Apple uses.

See [XCODE-TOOLS.md](XCODE-TOOLS.md). The runtime doesn't provide Apple frameworks such as UIKit.

**Only run programs you trust.** A program can read and write your files and start host  
programs with your privileges. This applies in both modes.

## How it works

```text
 Mach-O program: thin or universal, static or dyld-linked
 armv6, armv7, armv7s, armv7k, arm64, arm64_32, x86_64; iOS, watchOS, tvOS,
 visionOS, their simulators, Mac Catalyst, macOS

 $ emu-run [--arch A] [--cpu C] [--native] program [args]
                                       │
                                       ▼
 ┌──────────────────────────── emu-run: loading ─────────────────────────────┐
 │ 1. pick the slice of a universal binary (--arch, --cpu or the host)       │
 │ 2. map the segments of the program                                        │
 │ 3. dyld-linked: map libsystem and the dylibs of /usr/lib and              │
 │    /System/Library that the runtime has (libc++, libz, libresolv,         │
 │    stand-ins), all from build/macho-runtime/<variant>/, and the program's │
 │    own dylibs (@rpath, @loader_path, --lib-dir), each in the program's    │
 │    slice                                                                  │
 │ 4. rebase and bind (opcodes or chained fixups), lazy imports up front;    │
 │    an unresolved import stops here with exit 118                          │
 │ 5. publish images, initializers, TLS and unwind info to the runtime       │
 │ 6. stack with argv and envp (empty, plus --env); start in the startup     │
 │    code of the runtime, which runs the initializers and calls main        │
 └─────────────────┬───────────────────────────────────────┬─────────────────┘
                   │ default                               │ --native
                   ▼                                       ▼
 ┌───────────── Unicorn ─────────────┐   ┌───────────── native ──────────────┐
 │ Emulates the CPU. Runs on any     │   │ Linux only, on the host's own     │
 │ host (Linux or macOS) and runs    │   │ architecture: x86_64 on x86_64;   │
 │ every guest architecture above.   │   │ arm64, arm64_32 and 32-bit ARM on │
 │                                   │   │ aarch64.                          │
 │ CPU models: 1176, a8, a15, a7,    │   │                                   │
 │ max, haswell and others.          │   │ A helper process (helper32,       │
 │ --check-align checks alignment.   │   │ helper64, helper-x86_64) maps the │
 │                                   │   │ program from shared memfds and    │
 │ Threads take turns on one CPU:    │   │ runs it on the host CPU. seccomp  │
 │ each runs N instructions          │   │ turns each system call into       │
 │ (--slice), then the next one. A   │   │ SIGSYS, and the handler sends the │
 │ switch never happens inside the C │   │ registers to the loader.          │
 │ library. Waits advance the clock. │   │                                   │
 │ If all threads wait, the program  │   │ By default every guest thread     │
 │ ends with exit 122.               │   │ runs on its own host thread, so   │
 │                                   │   │ all threads run in parallel on    │
 │                                   │   │ several CPUs. With                │
 │                                   │   │ --green-threads they take turns   │
 │                                   │   │ on one CPU instead, switched by a │
 │                                   │   │ timer.                            │
 └─────────────────┬─────────────────┘   └─────────────────┬─────────────────┘
                   │ svc, syscall                          │ SIGSYS
                   └───────────────────┬───────────────────┘
                                       ▼ Darwin system calls and Mach traps
 ┌────────────────────────── emu-run: system calls ──────────────────────────┐
 │ Files: open, read, stat and the rest, with Darwin's struct layouts and    │
 │ errno values.                                                             │
 │ Processes: posix_spawn and exec. A Mach-O program runs through emu-run    │
 │ again; a host program starts directly.                                    │
 │ Memory: anonymous mmap and munmap (64-bit programs get up to 188 GB),     │
 │ Mach vm_allocate. Also time and threads.                                  │
 │ An unsupported call stops the program with exit 120.                      │
 └─────────────────────────────────────┬─────────────────────────────────────┘
                                       ▼
                              Linux or macOS host
```

## Run a first test on Linux

Start in the directory containing this README. For this example, put an unpacked iPhoneOS SDK  
with arm64 support in `sdks/`. A symlink such as `sdks/iPhoneOS27.3.sdk` works too.

You'll need Bash with `wait -n`, Git, Make, CMake, Python 3, a C++14 compiler and a recent LLVM  
release with `clang`, `clang++` and `llvm-ar` in `PATH`. With its own Unicorn build, the loader also  
links against `libatomic`.

On Debian and Ubuntu, install the build dependencies with

```sh
sudo apt update
sudo apt install build-essential git cmake python3 clang llvm lld \
  libxml2-dev uuid-dev zlib1g-dev
```

The first build downloads compiler-rt, libunwind, cctools-port and libtapi into `tmp/`, and Unicorn  
if the system has none (see below).  
Use a released Clang version since the build looks up the corresponding `llvmorg-<version>` tag.  
The build skips cctools-port and libtapi if `xcrun -f ld` finds ld64 with TAPI support and the  
architecture, as in OSXCross with the `stable` or `latest` flavor. lld does not work. Set  
`LD64=<path>` to use a particular ld64.

If `pkg-config` finds Unicorn 2.1 or newer (for example `pacman -S unicorn` or  
`brew install unicorn`), the loader takes its headers and does not build its own. It loads  
`libunicorn.so.2` (`libunicorn.2.dylib` on macOS) with `dlopen` when it first needs Unicorn.  
`--native` never loads it, so a host without Unicorn can run native programs. If the library is  
missing, the loader prints an error. Set `EMU_UNICORN_LIB=<path>` to load a library from another  
location. `make UNICORN_DLOPEN=0 loader` links the system library at build time instead.  
Without a system Unicorn, the build compiles Unicorn 2.1.4 and links it statically.  
`make UNICORN_SYSTEM=0 loader` builds 2.1.4 even with a system Unicorn.

```sh
make -j"$(getconf _NPROCESSORS_ONLN)" loader
export EMU_ARCH=arm64
src/macho-runtime/build.sh

tests/clang-ref -O2 -c tests/selftest/print.c -o tmp/print.o
tests/link-static -o tmp/print tmp/print.o
./emu-run --env TEST=1 tmp/print hello
```

The first line should read `argc=2 argv1=hello env=TEST=1`. The last line, `atexit`, comes from  
a handler that [print.c](tests/selftest/print.c) registers before it calls `printf`.

To try your own test case, replace `tests/selftest/print.c` with your source file. To test GCC, replace  
the compile command with your cross-compiler's `-c` command and keep the link step the same.  
`tests/link-static` adds the startup code, `libc.a` and compiler-rt's builtins. To test GCC's  
builtins as well, pass `--helpers=/path/to/libgcc.a` to `tests/link-static`.

If you already have a Mach-O executable, run `./emu-run ./program [args...]`. The loader  
reads the architecture from the executable. `EMU_ARCH` and `EMU_PLATFORM` tell the build and test  
scripts what to compile.

## Running on macOS

With the Xcode Command Line Tools installed and `cmake` in your `PATH`, build the C++ loader  
on the Mac. Without Unicorn from Homebrew, the first build downloads and compiles it.

```sh
make -j"$(getconf _NPROCESSORS_ONLN)" loader
```

You can now copy the statically linked `tmp/print` from the [Linux example](#run-a-first-test-on-linux)  
to the same path on the Mac and run it without an iPhoneOS SDK.

```sh
./emu-run --env TEST=1 tmp/print hello
```

For dynamically linked programs, run `make rt` on Linux and copy `build/macho-runtime/` to the  
same location on the Mac. On macOS, `make` skips the runtimes and native helpers. The loader  
runs everything under Unicorn and rejects `--native` with exit status 2.

To run the arm64 self-tests, run `EMU_RUN=emu-run EMU_ARCH=arm64 tests/selftest.sh` on Linux  
first. Copy `tmp/selftest-arm64/` along with the runtime, keeping the executable bits. Then  
run this on the Mac.

```sh
EMU_PREBUILT=1 EMU_RUN=emu-run EMU_ARCH=arm64 tests/selftest.sh -v
```

`EMU_PREBUILT=1` reuses the Mach-O binaries. You can ignore the SDK lookup warning in this mode.  
The script still builds a local copy of `print.c` with `cc` to compare its output. If you also  
copy `tmp/selftest-armv7/` and `tmp/selftest-x86_64/` and their runtimes, you can run all three  
suites with `EMU_PREBUILT=1 make check`.

## Pick an SDK

[env.sh](env.sh) selects the newest SDK for the platform whose libSystem stub lists the requested  
architecture. Set `EMU_SDK_DIR=<dir>` to search another directory. To pin an SDK, point it at a  
directory containing just that SDK. Use `CLANG_DIR=<dir>` to select the LLVM bin directory.

| `EMU_ARCH` | Default target | Example SDK | Default Unicorn CPU |
|---|---|---|---|
| `armv6` | iOS | `iPhoneOS4.2.sdk` | `1176` |
| `armv7` (default) | iOS | `iPhoneOS11.4.sdk` | `a8` |
| `armv7s` | iOS | `iPhoneOS11.4.sdk` | `a15` |
| `armv7k` | watchOS | `WatchOS27.3.sdk` | `a7` |
| `arm64_32` | watchOS | `WatchOS27.3.sdk` | `max` |
| `arm64` | iOS and iPadOS | `iPhoneOS27.3.sdk` | `max` |
| `x86_64` | iOS Simulator | `iPhoneSimulator27.2.sdk` | `haswell` |

For armv6 you need an iPhoneOS SDK older than 6.0. For armv7 and armv7s use one older than 16.0.  
`arm64_32` runs AArch64 instructions with 32-bit pointers. The loader keeps its mappings below 4 GB.

On arm64 and x86_64, set `EMU_PLATFORM` to build for another platform. x86_64 supports the  
simulators, Mac Catalyst and macOS. Both Mac targets use the MacOSX SDK.

| Platform | Device | Simulator |
|---|---|---|
| iOS | `ios` | `ios-sim` |
| tvOS | `tvos` | `tvos-sim` |
| watchOS | `watchos` | `watchos-sim` |
| visionOS | `xros` | `xros-sim` |
| Mac Catalyst | `macabi` | |
| macOS | `macos` | |

To build and test the arm64 macOS runtime on Linux, run these commands in a subshell so the  
settings don't carry over to the next test.

```sh
(
  export EMU_ARCH=arm64 EMU_PLATFORM=macos
  src/macho-runtime/build.sh && EMU_RUN=emu-run tests/selftest.sh -v
)
```

## Build and test the emulator

`make` builds the C++ loader, the native helpers and every runtime whose SDK is in `sdks/` (on macOS only the loader).  
The helpers need `clang` and `ld.lld` in `PATH`. You can override them with `CC=<path>` and `LD=<path>`.

| Command | What it builds |
|---|---|
| `make loader` | `build/loader/emu-run` and the symlinks `emu-run` and `emu-run-native`. Use `make CXX=clang++ loader` to build with Clang. |
| `make helpers` | The three Linux helpers in `build/native-runner/`. |
| `make rt` | Missing runtimes and those whose sources or `env.sh` changed. See `tmp/<variant>.log` for the compiler and linker commands. |
| `make rt-all` | All available runtimes. Use this after switching SDKs or compilers. |
| `make rt LIBCXX=1 ZLIB=1` | The runtimes with the optional dylibs of `/usr/lib` (see [Dynamic linking](#dynamic-linking)). Use `make rt-all` to add them to runtimes that already exist. |
| `make clean` | Removes `build/` and keeps the downloads and tools in `tmp/`. |

On Linux with just one SDK, run the self-tests for your target directly.

```sh
EMU_RUN=emu-run EMU_ARCH=arm64 tests/selftest.sh -v
```

`make check` runs arm64, armv7 and x86_64 under Unicorn. On x86_64 Linux it also runs x86_64  
natively, on aarch64 Linux arm64 and armv7 (armv7 needs a CPU with AArch32, such as the RK3399).  
It builds the loader but leaves the runtimes and helpers alone. A target without an SDK is  
skipped. On a Mac, use the [prebuilt tests](#running-on-macos).

The tests deliberately crash some programs. [selftest.sh](tests/selftest.sh) checks their exit codes  
and saves the executables, compiler and linker logs, stdout and stderr in `tmp/selftest-<arch>/`  
(with a `-native` suffix for native runs). Use `SELFTEST_OUT=<dir>` to keep runs for different  
platforms separate. To add a regression test, put the source in [tests/selftest/](tests/selftest/)  
and add the expected status to the appropriate table in the script.

## Dynamic linking

For a dynamically linked program the loader maps `build/macho-runtime/<variant>/libsystem`  
in place of Apple's libSystem. Clang builds this image against the SDK headers so the data  
types and structure layouts match the target. You don't need the SDK to run the binary.

For arm64 and x86_64, the loader checks `LC_BUILD_VERSION` for the platform. For example, an  
arm64 macOS executable uses `arm64-macos/libsystem` if present. If the platform image is missing,  
the loader falls back to `arm64/libsystem` or `x86_64/libsystem`. If a macOS symbol is missing,  
check that you built the macOS runtime first.

The loader follows the install name, expanding `@executable_path`, `@loader_path` and `@rpath`.  
Use `--lib-dir` to supply extra search directories. You can try this with the arm64 self-test  
that copies an executable away from its dylib.

```sh
./emu-run tmp/selftest-arm64/nodylib/dylib-main
# exits with 118 because @rpath/libselfdy.dylib is missing
./emu-run --lib-dir tmp/selftest-arm64 tmp/selftest-arm64/nodylib/dylib-main
# exits with 0
```

The loader resolves even lazy imports before `main`. An `undefined symbol` error can therefore  
come from a function you never call. Missing weak imports resolve to zero.

A dylib below `/usr/lib` that the loader does not find at its path or in `--lib-dir` is taken  
from the runtime directory by its file name. `build.sh` builds these:  

| File | Built | Contents |
|---|---|---|
| `libresolv.9.dylib` | always | `res_9_ninit` (fails), `res_9_getservers` and `res_9_ndestroy` (do nothing). |
| `libc++.1.dylib`, `libc++abi.dylib` | `LIBCXX=1`, every variant | libc++ and libc++abi of the llvm-project version of your Clang, configured like the SDK's. `libc++.1.dylib` re-exports `libc++abi.dylib`. Exceptions: DWARF (arm64, arm64_32, armv7k, x86_64) or SjLj (armv6, armv7, armv7s). |
| `libz.1.dylib` | `ZLIB=1`, every variant | zlib 1.3.1, from `zlib/` of the GCC tree or the pinned tarball of zlib.net. |
| `libobjc.A.dylib`, `Foundation`, `CoreFoundation`, `CoreAnalytics` | always; 32-bit ARM only `libobjc.A.dylib` | Stand-ins for the libraries that [Xcode's ld](XCODE-TOOLS.md) imports. They are found by their file name, also below `/System/Library/`. |

`LIBCXX=1` fetches `libcxx`, `libcxxabi` and `libc` of llvm-project into `tmp/` on the first build.  
Without the option a program that needs `/usr/lib/libc++.1.dylib` fails with status 118 and a  
message that names the option. [libcxx.cpp](tests/selftest/libcxx.cpp) and  
[zlib.c](tests/selftest/zlib.c) run in `selftest.sh` when the runtime has the dylibs.  

### C++ libraries and ARM exceptions

Choose one way to provide the C++ standard library for your program.

- Link GCC's libstdc++ statically.
- Provide `libstdc++.6.dylib` and its dependencies at runtime.
- Build the emulator's runtime with `LIBCXX=1` and link against its libc++.

| Architecture | Exception handling | Compiler flags |
|---|---|---|
| armv6, armv7, armv7s | SjLj (setjmp/longjmp) | No extra flag required for unwinding |
| armv7k | DWARF with LLVM's libunwind | `-femit-dwarf-unwind=dwarf-only` |
| arm64, arm64_32 | DWARF with LLVM's libunwind | No extra flag required for unwinding |

**Why armv7k needs DWARF-only output.** Its libunwind cannot read compact unwind information.  
When a function has compact unwind information, ld64 drops its DWARF entries. The flag keeps  
the DWARF entries that libunwind needs.

**Older iPhoneOS SDKs** have two limitations that affect the runtime build and self-tests.

- **armv6:** The 4.2 SDK's C headers are too old. The runtime uses headers from the newest  
  iPhoneOS SDK that still supports armv7. Its armv6 dylibs use a flat namespace so functions  
  missing from the 4.2 libSystem stub resolve by name in the runtime's libsystem.
- **armv6 and armv7:** Neither SDK provides a usable libc++. The self-test compiles with  
  headers from llvm-project and links against the dylibs in the runtime directory.

### Starting other programs

A guest can start a program with `posix_spawn`, `posix_spawnp`, `execve` or `execvp` in both  
Unicorn and native mode. Only Unicorn supports `fork`.

| Program started by the guest | How it runs |
|---|---|
| Thin or universal Mach-O | A new `emu-run` process uses the same options and environment. |
| Mach-O on a macOS host | Only the original guest executable runs under emulation again. Other Mach-O programs run natively. |
| ELF executable (such as GNU `ld`) or script with a `#!` line | The host runs it directly. |

The host starts the program with the guest's arguments, environment, working directory and  
file descriptors. This includes pipes and the effects of `dup2`, `close` and `open` file actions.  
For child processes, `waitpid` and `wait4` report the exit status or terminating signal.

`emu-run` starts the guest with an empty environment unless you pass `--env` or `--host-env`.  
`emu-run-native` and `emu-binfmt` pass the environment of the calling process. If `PATH` is missing,  
`getenv("PATH")` returns `/usr/local/bin:/usr/bin:/bin`. This lets programs such as Clang  
find host tools by name. See [spawn-host.c](tests/selftest/spawn-host.c) for the tests.

### Terminals

`isatty` and `ioctl(fd, TIOCGWINSZ)` ask the loader whether the host descriptor is a terminal. This  
works for standard input, output and error and for files the program opened, in Unicorn and native  
mode. On a terminal, `TIOCGWINSZ` returns the host window size (24 by 80 if the host reports none); on  
anything else both fail with `ENOTTY`. `tcgetattr`, `tcsetattr` and `ioctl(fd, TIOCGETA)` always fail  
with `ENOTTY`, so a program cannot switch off echo or enter raw mode. `tcgetattr` fails too because  
programs that read a password often check only it and would otherwise show the password.  
Programs that choose escape sequences by `isatty(2)` and `TERM` need the environment of the host:  
use `emu-run --host-env` or `emu-run-native`.

### Xcode's clang and ld

macho-emu runs the `clang` and `ld` of Xcode and of the Command Line Tools, natively or under Unicorn.  
See [XCODE-TOOLS.md](XCODE-TOOLS.md) for setup, commands and timings.

### Universal binaries

Without options, the loader runs the 32-bit ARM slice of a universal binary, then arm64,  
arm64_32 and x86_64. `--cpu` prefers the slice of its CPU, `--native` the slice of the host.  
`--arch NAME` runs exactly that slice and fails with status 118 if the file has none.

Dylibs follow the program as with dyld: the slice of the same CPU type, and on 32-bit ARM the  
best subtype the CPU runs (armv7s, then armv7, then armv6).

## Debug a failing test

Put loader options before the executable. Everything after it goes into the program's `argv`.

| Option | Effect |
|---|---|
| `--timeout S` | Stop after S seconds of wall time (default 10, 0 disables the timeout). A program that waits in a host call, such as a `read` from a pipe, ends about a second later. |
| `--max-insns N` | Stop after N instructions. Useful for reproducing a loop at the same instruction. |
| `--env NAME=value` | Add one variable to the program's initially empty environment. Repeat for more variables. |
| `--host-env` | Pass the environment of the calling process. A variable set with `--env` replaces the one of the process. `emu-run-native` and `emu-binfmt` do this without the option. The selftests use `emu-run --native` and keep the empty environment. |
| `--lib-dir DIR` | Search DIR after the paths recorded in the binary. Repeat for more directories. |
| `--trace[=FILE]` | Log every system call (thread, name, arguments, result), process launches and the frame chain on `abort()` to stderr, or to FILE. |
| `--stack-mb N` | Set the main thread's stack size in MiB (default 4). |
| `--arch NAME` | Run the [slice](#universal-binaries) NAME of a universal binary: `armv6`, `armv7`, `armv7s`, `armv7k`, `arm64`, `arm64_32`, `x86_64` or `x86_64h`. |
| `--cpu NAME` | Override the [default CPU](#pick-an-sdk). Other models include `a9`, `a53`, `a57`, `a72`, `nehalem`, `skylake` and `qemu64`. |
| `--check-align` | Check alignment on 32-bit ARM for instructions such as `ldrd`, `stm` and `vldm`. This slows execution considerably. |
| `--slice N` | Give each runnable thread N instructions per turn (default 20000). |
| `--slice-us US` | With `--native --green-threads`, give each runnable thread US microseconds per turn (default 1000). |
| `--fixed-clock` | Keep the clocks still, as before the emulator had real ones: `time` and `gettimeofday` return 0 and `clock_gettime` advances by one microsecond for every reading. The environment variable `EMU_FIXED_CLOCK=1` does the same. Use it when output must be the same on every run. |
| `--green-threads` | With `--native`, let the threads take turns on one CPU as under Unicorn, instead of running each on a host thread. Without `--native` it changes nothing. |
| `--unicorn` | Emulate the CPU with Unicorn (default). |
| `--native` | Run on the host CPU (Linux only). |

The loader returns the program's exit status. `abort()` gives 134. For loader failures, check  
stderr for the `emu-run:` diagnostic as well as the status. A test can return the same number.

| Status | Meaning |
|---|---|
| 2 | Invalid loader arguments |
| 111 | Undefined instruction |
| 112, 113, 114 | Read, write or instruction fetch at an unmapped address, respectively |
| 115 | Memory protection fault |
| 116 | Unaligned access detected by `--check-align` |
| 117 | Time or instruction limit reached |
| 118 | Unsupported image, missing dylib or unresolved import |
| 119 | Internal error or missing loader executable |
| 120 | Unsupported system call |
| 121 | Other CPU exception, e.g. `bkpt` |
| 122 | Deadlock |

### Threads

Unicorn runs `pthread_create` and `std::thread` on a single emulated CPU. Threads take turns  
in round-robin order. A blocking call gives up the rest of the turn. If all threads are waiting,  
the clock jumps to the next timeout, so a lone `sleep(3600)` returns immediately. If no thread  
has a timeout, the loader reports a deadlock.

Try a smaller `--slice` to change how threads interleave. The scheduler avoids switching threads  
inside the C library. Tests that depend on two cores executing simultaneously won't reproduce  
that behaviour here.

With `--native`, every guest thread runs on a thread of the host and the threads run at the  
same time: atomics, memory ordering and contention are real. `--timeout` is then the only limit  
for a program that deadlocks (exit 117; the loader cannot see that all threads wait), and  
`sleep` and timed waits take their real time. The C library and the pthread functions use locks and  
atomic operations for this, so a program that is correct on a real Mac is correct here.  
`fork` returns `ENOTSUP` in this mode.

`--native --green-threads` keeps the behavior of Unicorn on the host CPU. The threads take turns  
on one CPU. A timer ends each turn instead of an instruction count, so the threads interleave  
differently than under Unicorn. Use `--slice-us` to set the length of a turn. A thread that blocks  
or yields gives up the rest of its turn. The helper keeps the registers, the flags and the FP and  
SIMD registers of each thread that does not run. The other rules of the scheduler apply as under  
Unicorn: no switch inside the C library, the virtual clock and exit 122.

`pthread_t` is a pointer to the thread's structure, as on Darwin, so `pthread_cleanup_push` and  
`pthread_cleanup_pop` work. `pthread_cancel` takes effect at a cancellation point: `pthread_testcancel`,  
`pthread_cond_wait` and `pthread_cond_timedwait`, `pthread_join`, `sleep`, `usleep` and `nanosleep`. A thread  
blocked in one of them is woken. The cleanup handlers and the key destructors run, and `pthread_join` returns  
`PTHREAD_CANCELED`. `PTHREAD_CANCEL_ASYNCHRONOUS` is accepted but behaves like the deferred type, and a blocking  
system call such as `read` is no cancellation point. `pthread_kill` with signal 0 checks that the thread exists,  
and a signal to the calling thread is `raise`; a signal to another thread fails with `ENOSYS`.  
`pthread_attr_setstack` uses the size and ignores the address. There are up to 511 thread-specific keys  
(`PTHREAD_KEYS_MAX`).

### Time and CPUs

`time`, `gettimeofday`, `clock_gettime`, `mach_absolute_time` and the timed waits (`pthread_cond_timedwait`,  
`dispatch_semaphore_wait`, `dispatch_group_wait` with `dispatch_time` or `dispatch_walltime`) follow the clocks  
of the host. Under Unicorn and with `--green-threads`, the clocks also include the time that the scheduler  
skipped when all threads waited for a timeout. A lone `sleep(3600)` still returns at once, and the clocks have  
moved by that hour. With `--native` and real threads, the helper reads the clock itself, without asking the loader.  
`--fixed-clock` stops the clocks.

With `--native` and real threads, `sysconf(_SC_NPROCESSORS_ONLN)`, `sysctl` and `sysctlbyname` (`hw.ncpu`,  
`hw.activecpu`, `hw.logicalcpu`, `hw.physicalcpu` and their variants) and `host_info` report the number of CPUs  
that the loader may run on (the affinity of the process, as `nproc` counts them). Under Unicorn and with  
`--green-threads`, the answer is 1.

### Native mode

`./emu-run-native ./program` is shorthand for `./emu-run --native --host-env ./program`.  
`./emu-run ./program` and `./emu-run --unicorn ./program` both use Unicorn.  
The two mode flags are mutually exclusive.

On x86_64 Linux, use `--native` for x86_64 binaries. On aarch64 Linux you can run arm64 and  
arm64_32 binaries. For 32-bit ARM code you also need a CPU with AArch32 and a kernel built with  
`CONFIG_COMPAT`. On older ARMv8 boards, compile arm64 macOS programs with `-mcpu=generic` to  
avoid instructions that Clang emits for its default Apple M1 target.

A helper process maps the program into memory shared with the loader. When the program makes  
a system call, seccomp traps it and the helper passes the registers to the loader. Both modes  
use the same system call handlers and C library. Each guest thread is a thread of the helper with  
a channel of its own to a thread of the loader.

The kernel refuses a mapping below `vm.mmap_min_addr`. A static armv7, armv7k or arm64_32 program  
starts at 0x1000 or 0x4000. On a host with a higher limit (Android sets 32768) the helper then ends  
with status 121. Lower the limit as root (`sysctl vm.mmap_min_addr=4096`), or link the program with  
`-pagezero_size 0x10000`. `EMU_LDFLAGS="-pagezero_size 0x10000" tests/selftest.sh` builds the static  
test programs that way.

Native mode runs [threads](#threads), up to 64 as under Unicorn. It ignores `--max-insns` and  
`--check-align`. Use `--timeout` to stop a runaway test. The host CPU determines which  
instructions work.  
`SIGILL` gives 111, `SIGSEGV` and `SIGBUS` give 112, and `SIGFPE` and `SIGTRAP` give 121.  
For a memory fault, rerun under Unicorn to distinguish a bad read from a write or fetch.

### Run Mach-O files directly

On Linux, binfmt_misc can start Mach-O files without `emu-run` in front: `./clang --version`, or  
`clang` found through `PATH`. The kernel then starts `emu-binfmt`, a symlink to the loader that  
`make loader` creates, with the path of the file. Check that binfmt_misc is available:

```sh
tools/binfmt.sh status
```

If it says that binfmt_misc is not mounted, mount it as root with  
`mount -t binfmt_misc binfmt_misc /proc/sys/fs/binfmt_misc`. The kernel needs to be built with  
`CONFIG_BINFMT_MISC`, which an Android kernel may lack.

Register the entries as root, with `-n` to see first what would be done. Remove them again with  
`unregister`.

```sh
tools/binfmt.sh -n register
sudo tools/binfmt.sh register
sudo tools/binfmt.sh unregister
```

Registrations are lost at reboot. For a permanent one, write the entries for systemd-binfmt  
and let it load them:

```sh
tools/binfmt.sh conf | sudo tee /etc/binfmt.d/macho-emu.conf
sudo systemctl restart systemd-binfmt
```

The interpreter path in the entries is the absolute path of `emu-binfmt`, so register again after  
you move the directory. `-i PATH` selects another interpreter.

**Entries.** The three entries match the first 8 bytes of a file:

| Entry | Matches |
|---|---|
| `macho-emu-64` | thin x86_64 and arm64 (`MH_MAGIC_64`, CPU type 0x01000007 or 0x0100000c) |
| `macho-emu-32` | thin 32-bit ARM and arm64_32 (`MH_MAGIC`, CPU type 0x0c or 0x0200000c) |
| `macho-emu-fat` | universal files (`0xcafebabe` or `0xcafebabf`) with at most 31 architectures |

A Java class file starts with the same bytes as a universal file: `0xcafebabe`, then a version.  
The mask requires the last byte of the architecture count to be below 32, and the major version of a  
class file is at least 45, so no class file matches. Thin i386 files do not match (the emulator does  
not run them). [binfmt-magic.sh](tests/binfmt-magic.sh) applies the masks to generated headers  
and to files that you name.

**Flags.** The entries use `P` and `O`:

- `P` keeps the original `argv[0]`. Without it the kernel replaces `argv[0]` with the full path, and  
  a program that looks at its own name (a multi-call tool, `clang++`, Clang's driver mode) sees the  
  wrong one. The kernel runs `emu-binfmt PATH ARGV0 ARG...`.
- `O` makes the kernel open the file and pass the descriptor. The loader reads the program from it,  
  so a file that you can execute but not read starts too. The loader reads dylibs and other files  
  by path as usual.
- `C` is not used. It would run the loader with the setuid and setgid credentials of the file.
- `-F` adds `F`: the kernel opens `emu-binfmt` at registration. That makes it work in chroots  
  and containers where the path does not exist. A rebuilt loader takes effect only after you  
  register again.

**Behavior.** A program started this way runs like a host program, not like under `emu-run`:  
it gets the environment of the calling process (`emu-run` starts with an empty one), and there is  
no time limit (`emu-run` stops after 10 seconds). The loader uses native mode if the file has a  
slice for the host (x86_64 on x86_64; arm64, arm64_32 and 32-bit ARM on aarch64) and Unicorn  
otherwise. Set `EMU_BINFMT_UNICORN=1` to use Unicorn anyway, for example on a CPU that lacks  
instructions the program needs. There is no way to pass `--arch`, `--cpu` or `--env`. Use `emu-run`  
for that. Programs that the guest starts run through `emu-run` as before.

To try it without root, `unshare -Urm` gives a shell with its own binfmt_misc mount (Linux 6.7 or  
later) in which `tools/binfmt.sh register` works. [binfmt-run.sh](tests/binfmt-run.sh) does that and  
checks `argv[0]`, arguments, the environment, the exit status and an unreadable file. `make check`  
runs only the magic test.

On an Android phone with an Arch chroot, binfmt_misc is part of the kernel, not of the chroot. Check  
`grep binfmt /proc/filesystems` and `ls /proc/sys/fs/binfmt_misc` from inside the chroot as root. If  
the directory is missing, mount it as above. The kernel looks up the interpreter path in the  
namespace of the process that starts the program. If that namespace does not see the chroot's  
files, register with `-F`. This is not tested.

## Test a compiler

Start with the same source, target and optimization level in GCC and Clang. If both builds  
fail the same way, check the runtime and the test's assumptions before investigating code  
generation. If only GCC fails, check whether switching from libgcc to compiler-rt changes  
the result.

- [run-torture.py](tests/run-torture.py) runs GCC's C torture tests. Its `compare` command  
  compares two result files.
- [run-dejagnu.sh](tests/run-dejagnu.sh) and [run-dejagnu-cxx.sh](tests/run-dejagnu-cxx.sh)  
  run GCC's DejaGnu tests with the `macho-emu` board. Set `G=<dir>` if the GCC sources are  
  somewhere other than the parent directory.
- [abi/](tests/abi/) and [abi-cxx/](tests/abi-cxx/) mix GCC and Clang callers and callees  
  on 32-bit ARM. The C++ tests also pass exceptions across that boundary.
- [run-helpers-test.sh](tests/libgcc/run-helpers-test.sh) compares libgcc with compiler-rt.  
  [dylib-tests.sh](tests/dylib-tests.sh) compares static and dynamic links.

For example, to run GCC's `execute.exp` for arm64_32, adjust the SDK and library paths below.  
Use `execute.exp=2000*` in single quotes to narrow the run to matching tests.

```sh
EMU_RUN=emu-run EMU_ARCH=arm64_32 EMU_VERSION_MIN=10.2 \
  GCC_UNDER_TEST="arm64_32-apple-darwin27.3-gcc -mwatchos-version-min=10.2 -isysroot $PWD/sdks/WatchOS27.3.sdk" \
  EMU_HELPERS="/path/to/libgcc.a /path/to/libemutls_w.a" \
  tests/run-dejagnu.sh -o "$PWD/tmp/dg" execute.exp
```

In an earlier arm64 run, 8,326 of 8,332 GCC test programs produced the same output here and in  
the iOS Simulator. The other six printed stack addresses.

## C library notes

The C library in [src/macho-runtime/](src/macho-runtime/) is small. It covers the functions that the  
tests and the Clang and GCC drivers need, and the ones that the tools of OSXCross (`codesign`,  
`xc-sdk-gen`, `xcodebuild`) call.  

Real implementations of the functions that are easy to miss:  

- Files: `open` (with the errno values of Darwin), `read`, `write`, `pread`, `pwrite`, `lseek`,  
  `stat`, `rename`, `unlink`, `mkdir`, `rmdir`, `chdir`, `mkstemp`, `chmod`, `truncate`, `dup2`, `pipe`.  
- Processes: `fork`, `execve`, `execv`, `execvp`, `posix_spawn`, `posix_spawnp`, `waitpid`.  
  `execvp` searches `PATH` of the current environment (default `/usr/bin:/bin`).  
- Directories: `opendir`, `fdopendir`, `readdir`, `readdir_r`, `rewinddir`, `telldir`, `seekdir`, `closedir`, `dirfd`
  with `d_type`, `d_namlen`, `d_ino` and `d_seekoff` (the host lists the whole directory when it is opened), and
  `symlink`, `readlink`, `link`.  
- Environment: `getenv`, `setenv`, `unsetenv` (they change `environ` of the program only).  
- Mach: `mach_task_self`, `mach_host_self`, `host_page_size` (16 KiB on arm64 and arm64_32,  
  4 KiB on x86_64 and 32-bit ARM), `host_statistics64` with `HOST_VM_INFO64` (only `free_count`, from  
  the memory that the host has available), `vm_allocate`, `vm_deallocate`, `vm_remap`. `mmap` (anonymous) and `munmap` give 64-bit programs  
  up to 188 GB of address space, and the memory of a freed block goes back to the host with `--native`;  
  32-bit programs get 1 GB.  
- Numbers: `atof`, `strtod`, `arc4random` (from the host).  
- Standard I/O on files (64-bit variants): `fread`, `fgets`, `fseek`, `ftell`, `ungetc` and the like,  
  unbuffered, so the file offset is the stream position. `mktime`, `strptime`, `mach_absolute_time`,  
  `ldexp`, `exp2`, `inet_pton` and `inet_ntop` (IPv4 only), `uuid_unparse`, `getentropy`.  

Stubs that fail like a system without the feature (no abort, the errno values of Darwin):  

| Functions                                                      | Result                           |
|----------------------------------------------------------------|----------------------------------|
| `socket`                                                       | -1, `EAFNOSUPPORT`               |
| `connect`, `send`, `recv`, `setsockopt`, `getsockopt`, `accept`, `bind`, `listen`, `getpeername`, `getsockname`, `shutdown`, `recvfrom`, `recvmsg`, `sendmsg` | -1, `ENOTSOCK` |
| `getifaddrs`, `clonefile`, `fsctl`, `gethostuuid`, `kdebug_trace` | -1, `ENOTSUP`                 |
| `if_nametoindex`                                               | 0, `ENXIO`                       |
| `getaddrinfo`                                                  | `EAI_FAIL`                       |
| `gai_strerror`, `freeaddrinfo`                                 | a fixed text, nothing            |
| `getxattr`, `setxattr`, `removexattr`                          | -1, `ENOTSUP`                    |
| `tcgetattr`, `tcsetattr`                                       | -1, `ENOTTY`                     |

Guest file descriptors are host descriptors. `open` and `pipe` create them with `O_CLOEXEC` on  
the host. A program that is started with `posix_spawn` or `execve` therefore sees only the  
descriptors that the caller put on 0, 1 and 2 with `dup2` (or with `posix_spawn` file actions).  
Descriptors above 2 do not reach it, and `fcntl(F_SETFD)` does not change that.  
A child that `fork` made and that exits without `exec` works with Unicorn and with  
`--native --green-threads`, where the child of `fork` ends with SIGSEGV. With `--native` and real  
threads `fork` fails with `ENOTSUP`.

## Known limits

- The C library covers the functions needed by the tests and Clang. Math support is partial and  
  the emulator doesn't deliver signals to guest handlers.
- Unicorn can miss unaligned accesses on ARM and unaligned `movaps` on x86_64.  
  `--check-align` covers selected 32-bit ARM instructions only.
- Native 32-bit ARM needs a CPU that runs AArch32 and a kernel built with `CONFIG_COMPAT`. Where only  
  some cores run AArch32 (the Dimensity 9000), the kernel moves the program to them itself  
  (`allow_mismatched_32bit_el0`). The low addresses of 32-bit programs need a low `vm.mmap_min_addr`  
  (see [Native mode](#native-mode)).
- Up to 4096 threads can run at a time in 64-bit programs. Other programs take thread stacks (1 MB by default)  
  from 1 GB of address space that the heap shares, so they get about 900.  
  There's no `sem_*` support.  
  `pthread_cancel` is deferred only (see [Threads](#threads)).  
  armv6, armv7 and armv7s lack `__thread`.
- The runtime's image table holds the executable, libSystem and 254 dylibs. Beyond that,  
  initializers, thread-local storage and unwinding can fail. There's no `dlopen` support.
- The loader doesn't support arm64e or i386. For an x86_64h executable, use `--native` on an  
  x86_64 Linux host with the required CPU features. Unicorn lacks AVX support.

## Working on the emulator

For a missing C function, start in [src/macho-runtime/](src/macho-runtime/). After rebuilding  
the runtime, relink static tests to pick up the change. Dynamically linked tests load the new  
`libsystem` on the next run.

For a missing system call, check [the guest ABI](src/loader/syscalls/abi.h) and  
[the dispatcher](src/loader/syscalls/syscalls.cpp). The matching assembly stubs live in  
[src/macho-runtime/syscalls/](src/macho-runtime/syscalls/).

For a loader error, start with [Mach-O parsing](src/loader/macho/macho.cpp),  
[dylib lookup](src/loader/macho/loader.cpp) or [symbol binding](src/loader/macho/binding.cpp).  
[Machine::run](src/loader/core/machine.cpp) shows how the pieces fit together. See the  
[loader design notes](LOADER-DESIGN.md) for the execution loop and CPU backends.

## License

Copyright (C) 2026 Thomas Pöchtrager

- macho-emu is under the GNU General Public License, version 2 or later ([COPYING](COPYING)).  
  The `emu-run` executable links Unicorn (GPLv2) or loads it at run time.
- The runtime in [src/macho-runtime/](src/macho-runtime/), which programs link, is under the  
  MIT license ([LICENSE](src/macho-runtime/LICENSE)).

I designed macho-emu and reviewed the results. Most of the code was written by AI models  
(Claude, Codex).
