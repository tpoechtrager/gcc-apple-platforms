# GCC 16 for iOS, tvOS, watchOS, visionOS and Mac Catalyst

This fork brings GCC from macOS to the other Apple platforms. It is not part of the GCC project.

It is based on the [GCC 16 branch](https://github.com/iains/gcc-16-branch) of **[Iain Sandoe (iains)](https://github.com/iains)**, whose arm64 port for macOS made it possible.

On top of that, this fork adds:

- **A backend for 32-bit ARM Mach-O**: armv6, armv7, armv7s and armv7k. GCC never had one.
- **arm64_32** of the Apple Watch Series 4 to 8: arm64 with 32-bit pointers.
- **arm64 calls and structure layouts as in Clang**, also on macOS ([details](#compatibility-with-clang)).
- **Clang-compatible blocks** (`-fblocks`) in C, C++ and Objective-C.
  - ABI-compatible with Clang. Supports libdispatch (`dispatch_async`, ...), libc (`qsort_b`, ...), CoreFoundation and CoreAudio.
  - Foundation, AppKit, Security, Network and XPC remain unsupported due to other GCC limitations (Objective-C generics, Clang attributes).
  - Enabled by default on Apple platforms. Other systems require a blocks runtime (tested on Linux x86_64 with `-fblocks -lBlocksRuntime`).
- **Clang's attribute `using_if_exists`** for using-declarations in C++, which the libc++ headers of the Apple SDKs use.
  - A name that is not found is no error. As in Clang, it hides declarations of enclosing scopes, and a use of it is an error.
- **Clang's attribute `exclude_from_explicit_instantiation`** for members of class templates, which libc++ puts on most of its functions.
  - An explicit instantiation skips these members. Without the attribute, the libc++ headers force all of them inline, even at `-O0`.
- **Clang's `__builtin_available` and `@available`**, which check the version of the system at run time.
  - There is no warning for an unguarded call of a function that is newer than the deployment target (Clang's `-Wunguarded-availability`).
- **Built-in type traits in function signatures** such as `decltype(sizeof(__remove_pointer(T)))`, mangled as by Clang, on all targets.
- **Native Darwin TLS** (`__thread`, `thread_local`) on all architectures.
  - ABI-compatible with Clang, including `_ZTW` wrappers, `_tlv_atexit` and DWARF locations.
  - Older deployment targets (macOS < 10.7, iOS < 8, or < 9 on 32-bit ARM and in the iOS Simulator) fall back to emulated TLS with a warning instead of Clang's error.
  - Supports `-femulated-tls` and `-fno-emulated-tls`.

What's supported, in C and C++:

| Platform | arm64 | arm64_32 | armv7 | armv7s | armv7k | armv6 | x86_64 | i386 |
|---|---|---|---|---|---|---|---|---|
| macOS | ✅ |   |   |   |   |   | ✅ | ✅ |
| iOS | ✅ |   | ✅ | ✅ |   | ✅ |   |   |
| iOS&nbsp;Simulator | ✅ |   |   |   |   |   | ✅ |   |
| tvOS | ✅ |   |   |   |   |   |   |   |
| tvOS&nbsp;Simulator | ✅ |   |   |   |   |   | ✅ |   |
| watchOS | ✅ | ✅ |   |   | ✅ |   |   |   |
| watchOS&nbsp;Simulator | ✅ |   |   |   |   |   | ✅ |   |
| visionOS | ✅ |   |   |   |   |   |   |   |
| visionOS&nbsp;Simulator | ✅ |   |   |   |   |   | ✅ |   |
| Mac&nbsp;Catalyst | ✅ |   |   |   |   |   | ✅ |   |

Fortran was also tested for iOS and the iOS Simulator, and Obj-C for iOS.  
They may work on the other platforms too.

Not every combination of OS and hardware architecture has been tested on real hardware.  
See the [detailed status](#status) below for how the testing was done.

Not supported:

| Architecture | Used by | Why |
|---|---|---|
| arm64e | system code of iOS and macOS | pointer authentication ABI; GCC does not support it |

- **[Detailed status](#status)**: what works and where it was tested
- **[Building](#building)**
- **[Options](#options)**

The general GCC README is in [README](README), iains' notes on his branch in [README.iains.md](README.iains.md).

## Status

<details>
<summary>What works on which platform and architecture, and where it was tested</summary>

<blockquote>

<p></p>

On the iPhone 4S (armv7), 99.8 % of GCC's C execute tests pass. Most of the few that fail also fail with Clang.

The place after ✅ says where it was tested:

- **Sim**: the Xcode simulator of that platform (arm64 on GitHub's Apple silicon runners, x86_64 on an Intel Mac)
- **macOS**: directly on macOS (Mac Catalyst)
- **iPhone 4S**, **iPod 2G** (iPod touch 2G): on the device
- **Emu**: the emulator for Linux written for this port ([note 1](#note-1))
- **RK3399**, **Ryzen 9000**: the same emulator, with the program running directly on the CPU (RK3399 board: ARMv8.0 with 32-bit support; Ryzen 9000 PC: x86_64)

### iOS

| | arm64 | armv7 | armv7s | armv6 |
|---|---|---|---|---|
| C, C++ | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPod&nbsp;2G |
| C++ exceptions | ✅&nbsp;Emu<sup>[1](#note-1)</sup>&nbsp;<sup>[notes](#known-limitations)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPod&nbsp;2G |
| libgcc, libstdc++ (static) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPod&nbsp;2G |
| libgcc, libstdc++ (shared) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPod&nbsp;2G |
| GCC execute tests | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> |
| Random programs (Csmith) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> |
| `-flto` <sup>[2](#note-2)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> |
| Clang 23 built with GCC | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPod&nbsp;2G |
| OpenMP <sup>[3](#note-3)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S |
| Transactional memory (libitm) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> |
| Pointers to nested functions <sup>[4](#note-4)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPod&nbsp;2G |
| Blocks (`-fblocks`) <sup>[7](#note-7)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested | untested |
| Native TLS (`__thread`, `thread_local`) <sup>[8](#note-8)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;iPhone&nbsp;4S | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;emuTLS |
| Obj-C (without Foundation) <sup>[6](#note-6)</sup> | builds | builds | builds | untested |
| Debug info (lldb, without running) <sup>[5](#note-5)</sup> | ✅ | ✅ | ✅ | ✅ |
| Objects compatible with Clang | ✅ | ✅ | ✅ | ✅ |

### iOS Simulator

| | arm64 | x86_64 |
|---|---|---|
| C, C++ | ✅&nbsp;Sim | ✅&nbsp;Sim |
| C++ exceptions | ✅&nbsp;Sim&nbsp;<sup>[notes](#known-limitations)</sup> | ✅&nbsp;Sim&nbsp;<sup>[notes](#known-limitations)</sup> |
| libgcc, libstdc++ (static) | ✅&nbsp;Sim | ✅&nbsp;Sim |
| libgcc, libstdc++ (shared) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim |
| GCC execute tests | ✅&nbsp;Sim | ✅&nbsp;Sim |
| Random programs (Csmith) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim |
| `-flto` <sup>[2](#note-2)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| Clang 23 built with GCC | ✅&nbsp;Sim | ✅&nbsp;Sim |
| OpenMP <sup>[3](#note-3)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim |
| Transactional memory (libitm) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim |
| Pointers to nested functions <sup>[4](#note-4)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| Blocks (`-fblocks`) <sup>[7](#note-7)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| Native TLS (`__thread`, `thread_local`) <sup>[8](#note-8)</sup> | ✅&nbsp;Sim | ✅&nbsp;Emu<sup>[1](#note-1)</sup> |
| Obj-C (without Foundation) <sup>[6](#note-6)</sup> | builds | untested |
| Debug info (lldb, without running) <sup>[5](#note-5)</sup> | ✅ | ✅ |
| Objects compatible with Clang | ✅ | ✅ |

<sub>Sim = Simulator of Xcode, Emu = Emulator</sub>

<a name="note-1"></a>
<details>
<summary><b><sup>[1]</sup> About the emulator</b></summary>

<p></p>

This is not the iOS Simulator that comes with Xcode. The simulator does not emulate a CPU, it runs arm64 or x86_64 programs directly on the Mac. Even Apple silicon cannot run 32-bit ARM code.

So I had Claude and Codex write an emulator, [macho-run](https://github.com/tpoechtrager/osxcross-tools/tree/master/macho-run). It began in this repository and is now part of osxcross-tools. It uses the CPU emulation of [Unicorn](https://www.unicorn-engine.org/), which is based on QEMU. Around it, there is a loader for Mach-O programs, a minimal C library, and just enough system calls to get the tests running. It runs all the architectures above, also from universal binaries, and it is connected to DejaGnu, so GCC's own test suite runs in it as well.

On Linux, the same loader can also run a program directly on the CPU (`--native`), without Unicorn, when the CPU can execute the code: arm64, arm64_32 and the 32-bit ARM architectures on an RK3399 board, x86_64 on a PC. A seccomp filter hands every system call of the program to the loader. Unicorn checks alignment only for a few 32-bit ARM instructions, and only with `--check-align`, and it knows newer instructions than the RK3399 (ARMv8.0). So a few tests pass in Unicorn and fail on the board, for example `pr122000.c` on arm64_32, which uses an ARMv8.1 atomic instruction that the Apple S4 and later have.

To tell bugs in GCC from bugs in the emulator, the same tests were also built with Clang and run in it.

The emulator has its own small loader and C library, so it tests the generated code, not the dynamic linker and the system libraries of iOS. Those are only covered by a real device or the iOS Simulator. For arm64, where both exist, the emulator and the simulator agree: of the 8332 programs of GCC's execute tests (all optimization levels), 8326 give the same exit code and output; the other 6 print a stack address.

</details>

<a name="note-2"></a>
<details>
<summary><b><sup>[2]</sup> About -flto with -g</b></summary>

<p></p>

`dsymutil` of LLVM 23 cannot read the debug information of some programs that are built with `-g -flto`. It prints `Cann't parse input DWARF. Recursive dependence.` but still returns success, and the `.dSYM` then lacks the debug information. The program itself is fine.

This is not specific to iOS: it also happens on arm64 macOS, for example with `g++.dg/lto/pr52605`. The cause seems to be the new parallel DWARF linker of `dsymutil`, as `llvm-dwarfdump --verify` finds no errors in the output of GCC. `dsymutil --linker=classic` works, and so do LLVM 19 and 21.

</details>

<a name="note-3"></a>
<details>
<summary><b><sup>[3]</sup> About OpenMP</b></summary>

<p></p>

On 32-bit ARM, libgomp uses `_NSGetEnviron`. The iOS SDKs of that time export the function but do not declare it (there is no `crt_externs.h`), so it is a private symbol there. GCC declares it itself. In the current SDKs it is public.

</details>

<a name="note-4"></a>
<details>
<summary><b><sup>[4]</sup> About pointers to nested functions</b></summary>

<p></p>

GCC normally creates a small piece of code (a trampoline) at run time for this, which iOS does not allow. Here, libgcc contains a page of finished trampolines. At run time, this page is mapped with `vm_remap` next to a data page from which the trampolines read their targets, so no new code is created. libffi does the same on iOS.

arm64 uses the same method. GCC's tests for nested functions pass in the arm64 iOS Simulator, but the simulator does not enforce the code signing rules of a device, and I have no arm64 device to test it on.

</details>

<a name="note-5"></a>
<details>
<summary><b><sup>[5]</sup> About the debug info</b></summary>

<p></p>

The same C and C++ program was built with GCC and with Clang 23, at `-O0` and `-O2`, and checked with `llvm-dwarfdump --verify`, `dsymutil` and lldb 21, without running it: breakpoints on lines and functions resolve, and types (including bit-fields), global variables and the mixed source and disassembly match those of Clang. Variables of `__thread` and `thread_local` have the DWARF location that Clang emits for them (see [notes](#known-limitations)); no debugger has shown them yet. Stepping, expressions and other debugging of a running program have not been checked.

</details>

<a name="note-6"></a>
<details>
<summary><b><sup>[6]</sup> About Obj-C</b></summary>

<p></p>

Five small programs (classes and messages, categories, protocols, `@try`/`@catch`, fast enumeration and `@synchronized`, with their own root class instead of Foundation) compile and link with GCC for iOS arm64, armv7 and armv7s, at `-O0` and `-O2`. The class, method, protocol and category data in the objects equals that of Clang 23, apart from the order. Known differences: the ivar offset variables are 8 bytes on arm64 (Clang: 4), the image info flags differ before linking, and GCC does not use Clang's optimized runtime calls such as `objc_alloc_init`.

The programs ran in the emulator, but only with GCC's own libobjc (GNU runtime), not with the Objective-C runtime of iOS. `@property`, ARC and string literals were not tested. Blocks that capture Obj-C objects ran with the Objective-C runtime of the system on macOS and in the simulators ([note 7](#note-7)).

</details>

<a name="note-7"></a>
<details>
<summary><b><sup>[7]</sup> About blocks</b></summary>

<p></p>

What was tested:

- **macOS**: programs that check their own results, built with GCC and with Clang 23, ran directly for macOS and Mac Catalyst and in the simulators: arm64 on GitHub's Apple silicon runners (iOS, tvOS, watchOS and visionOS), x86_64 on macOS 26 (iOS, tvOS and watchOS). All pass with both compilers. They cover:
  - captures, `__block` variables, nested and global blocks, `Block_copy` and `Block_release`;
  - `qsort_b` and libdispatch: serial queues, groups, `dispatch_apply`, `dispatch_after`, `dispatch_once`, `dispatch_block_create`;
  - C++ objects with copy constructors and destructors in blocks, `__block std::string`, blocks in `std::function` and templates;
  - Obj-C objects in blocks with the Objective-C runtime of the system (without ARC): retain and release by `Block_copy`, `self` and ivars, `dealloc` after the last release;
  - blocks made by GCC and called, copied and released by code built by Clang, and the other way round.
- **Emulator** (arm64, armv7, armv7k, arm64_32 and x86_64), compared with Clang 23:
  - programs that mix GCC and Clang objects, C and C++, `-O0` and `-O2`: same output (the C programs also for arm64 tvOS, watchOS and visionOS);
  - the size and offsets of 197 block literals: identical;
  - the type signatures for 130 types: identical, except for the differences below;
  - the layout of the captured Obj-C objects for about 1700 random sets of captures: identical.
- **GCC's test suites**: GCC's tests for arm64 iOS in the emulator give the same results with blocks on as without them (24629 passing execute tests). The blocks tests of this fork (C, C++, Obj-C, Obj-C++) pass on Linux x86_64 with `-lBlocksRuntime`.
- **Real code built with GCC**: ld64 and 13 other tools of cctools, built on Linux, give the same output as when built with Clang. The C parts of libdispatch (swift-corelibs-libdispatch 6.2.2) pass 22 of 22 tests on Linux.
- **SDK headers**: the headers of the SDKs of all platforms were compiled with and without blocks, as C, C++ and Obj-C. No header that compiles without blocks fails with them.
- **Runtime libraries**: GCC and its runtime libraries, libstdc++ and libobjc included, build with blocks on for macOS, iOS, the iOS and watchOS simulators and arm64_32.

Differences from Clang:

- No ARC and no `__weak`, as GCC has no ARC.
- The type signature of a block that returns a const pointer, or takes an array or an `ext_vector_type` parameter, differs.
- On armv7, a block that captures a C++ object with a constructor or a virtual function together with a 16-byte vector is 64 bytes instead of 48. Only the code that creates the block uses the offsets, so calls between GCC and Clang code are not affected.
- The invoke function of a C++ block has no debug info entry of its own.

</details>

<a name="note-8"></a>
<details>
<summary><b><sup>[8]</sup> About native TLS</b></summary>

<p></p>

60 programs in C and C++ (`__thread`, `thread_local` with constructors and destructors, threads, extern, comdat and extern template variables), built with GCC, with Clang and mixed in all four combinations, at `-O0` and `-O2`:

- **macOS and the simulator** (GitHub runners): 60 of 60 on macOS arm64, natively and with emulated TLS on both sides, on macOS x86_64 (Rosetta) and in the arm64 iOS Simulator. GCC's TLS execution tests (`gcc.dg/tls`, `g++.dg/tls` and the aarch64 Darwin tests), compiled for macOS arm64: 324 of 324.
- **macOS 10.14**: 60 of 60 for x86_64 and i386 (macOS 10.7). GCC's TLS execution tests (`gcc.dg/tls`, `g++.dg/tls`) pass without failures for x86_64 and i386 (macOS 10.7) and for i386 with emulated TLS (macOS 10.6).
- **iPhone 4S** (iOS 9.3.5): 56 of 60. The 4 failures are the destructors of `thread_local` variables of the main thread, which iOS 9 does not run at exit, with GCC and with Clang. With emulated TLS on both sides 58 of 60, and 18 of 18 for iOS 8.0 (GCC only, emulated TLS). Clang 23, built by GCC with native and with emulated TLS, passes its tests on the phone in both builds.
- **Emulator**: 60 of 60 for macOS arm64 and x86_64, the arm64 and x86_64 iOS Simulator and iOS armv7. GCC's TLS tests (`gcc.dg/tls`, `g++.dg/tls`) and the mixed programs also pass for armv7s, armv7k and arm64_32.
- **armv6**: native TLS needs iOS 9, which armv6 never got, so armv6 uses emulated TLS by default; with `-mios-version-min=9.0` the programs run only in the emulator. On the iPod 2G (iOS 4.2.1), 9 of 9 test programs and 16 of 18 mixed programs (GCC only) pass. The 2 failures are the destructors of the main thread: the test links its own `__cxa_thread_atexit`, which does not run them at exit.
- **Alignment**: dyld aligns the thread-local block of a thread to 16 bytes. A variable with a larger alignment does not get it at run time, with Clang too.

</details>

The tables of the other platforms are shortened. What is not listed was not tested on its own, but the test suites cover it indirectly.

### watchOS

| | arm64 | armv7k | arm64_32 | arm64 (simulator) | x86_64 (simulator) |
|---|---|---|---|---|---|
| Devices | Series 9 and later | Series 1 to 3 | Series 4 to 8 | – | – |
| C and C++ | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| libgcc, libstdc++ (static) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| libgcc, libstdc++ (shared) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | builds |
| GCC execute tests | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;RK3399<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Ryzen&nbsp;9000<sup>[1](#note-1)</sup> |
| Random programs (Csmith) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Clang 23 built with GCC | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Blocks (`-fblocks`) <sup>[7](#note-7)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| Native TLS (`__thread`, `thread_local`) <sup>[8](#note-8)</sup> | untested | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested | untested |
| Platform and minimum version of the binaries checked | ✅ | ✅ | ✅ | ✅ | ✅ |
| Debug info (lldb, without running) <sup>[5](#note-5)</sup> | ✅ | ✅ | ✅ | untested | untested |

### tvOS

| | arm64 | arm64 (simulator) | x86_64 (simulator) |
|---|---|---|---|
| C and C++ | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| libgcc, libstdc++ (static) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| libgcc, libstdc++ (shared) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | builds |
| GCC execute tests | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Ryzen&nbsp;9000<sup>[1](#note-1)</sup> |
| Random programs (Csmith) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Clang 23 built with GCC | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Blocks (`-fblocks`) <sup>[7](#note-7)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | ✅&nbsp;Sim |
| Native TLS (`__thread`, `thread_local`) <sup>[8](#note-8)</sup> | untested | untested | untested |
| Platform and minimum version of the binaries checked | ✅ | ✅ | ✅ |
| Debug info (lldb, without running) <sup>[5](#note-5)</sup> | ✅ | untested | untested |

### visionOS

| | arm64 | arm64 (simulator) | x86_64 (simulator) |
|---|---|---|---|
| C and C++ | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | builds |
| libgcc, libstdc++ (static) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | builds |
| libgcc, libstdc++ (shared) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | builds |
| GCC execute tests | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Ryzen&nbsp;9000<sup>[1](#note-1)</sup> |
| Random programs (Csmith) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Clang 23 built with GCC | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Blocks (`-fblocks`) <sup>[7](#note-7)</sup> | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Sim | builds |
| Native TLS (`__thread`, `thread_local`) <sup>[8](#note-8)</sup> | untested | untested | untested |
| Platform and minimum version of the binaries checked | ✅ | ✅ | ✅ |
| Debug info (lldb, without running) <sup>[5](#note-5)</sup> | ✅ | untested | untested |

### Mac Catalyst

| | arm64 | x86_64 |
|---|---|---|
| C and C++ | ✅&nbsp;macOS | ✅&nbsp;macOS |
| libgcc, libstdc++ (static) | ✅&nbsp;macOS | ✅&nbsp;macOS |
| libgcc, libstdc++ (shared) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | builds |
| GCC execute tests | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | ✅&nbsp;Ryzen&nbsp;9000<sup>[1](#note-1)</sup> |
| Random programs (Csmith) | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Clang 23 built with GCC | ✅&nbsp;Emu<sup>[1](#note-1)</sup> | untested |
| Blocks (`-fblocks`) <sup>[7](#note-7)</sup> | ✅&nbsp;macOS | ✅&nbsp;macOS |
| Native TLS (`__thread`, `thread_local`) <sup>[8](#note-8)</sup> | untested | untested |
| Platform and minimum version of the binaries checked | ✅ | ✅ |
| Debug info (lldb, without running) <sup>[5](#note-5)</sup> | ✅ | untested |

### How it was tested

- **Test suites and random programs.** GCC's own test suites ran on real devices, in the simulators and in an emulator for Linux. Where the emulator and a simulator could be compared, they agree. About 24,000 random programs from [Csmith](https://github.com/csmith-project/csmith) give the same results as the host compilers, and no miscompilation was found. The [numbers](#test-numbers) are below.
- **A test for every fix.** Each change comes with a DejaGnu test that fails without it and passes with it. Before a change was taken over, the test suites ran again.
- **Test hardware and software.**
  - Devices: iPhone 4S (armv7, iOS 9.3.5) and iPod touch 2G (armv6, iOS 4.2.1), both jailbroken.
  - The simulators of Xcode: arm64 for iOS, tvOS, watchOS and visionOS, and Mac Catalyst on arm64, on GitHub's Apple silicon runners; the x86_64 iOS Simulator on an Intel Mac with macOS 26 and on GitHub's Intel runners.
  - An emulator, [macho-run](https://github.com/tpoechtrager/osxcross-tools/tree/master/macho-run), that runs the Mach-O programs on Linux:
    - Unicorn, which emulates the CPU: arm64, arm64_32, armv6, armv7, armv7s, armv7k and x86_64.
    - Native, directly on the CPU of the Linux host: x86_64 on a Ryzen 9000 PC; arm64, arm64_32, armv6, armv7, armv7s and armv7k on an RK3399 board (ARMv8.0 with 32-bit support).
- **Clang is the reference.** Calls, structure layouts and exceptions follow Clang:
  - Objects of GCC and Clang were linked together and run, in both directions: 88 runs in C and 16 in C++ with exceptions, without a failure.
  - The same kind of mixed programs passed in the arm64 simulators of iOS, tvOS, watchOS and visionOS on GitHub's Apple silicon runners.
  - Thread-local variables: 60 programs in C and C++ (`thread_local` with constructors and destructors, threads, comdat and extern variables), built with GCC, with Clang and mixed in all four combinations, ran on macOS arm64, on macOS x86_64 (Rosetta), in the arm64 iOS Simulator, on macOS 10.14 (x86_64, i386) and on the iPhone 4S. The only failures are on iOS 9: the destructors of the main thread, which do not run at exit with either compiler.
  - GCC's `struct-layout-1` test, compared with Clang, differs in 48 of 17375 structures, all with zero-width bit-fields of over-aligned types.
- **Real-world code.** Clang 23, built with this GCC, runs and compiles:
  - iPhone 4S and iPod touch 2G: it runs on both. On the iPhone, it produced the same 230 objects, byte for byte, as Clang on Linux. The iPod, with only 128 MB of RAM, was not used for that comparison. For armv6, Clang needed three workarounds for the iOS 4.2 SDK (`O_CLOEXEC`, `strnlen`, `<pthread/qos.h>`). The [terminal output](#clang-on-devices) of both is below.
  - Emulator, arm64, arm64_32, armv7k and armv7s: it compiled five C files with the same output as Clang on Linux, byte for byte. It also compiled and linked C and C++ programs that are identical to those of Clang on Linux and run in the emulator.
  - Emulator, arm64 on tvOS, watchOS, visionOS, their simulators, the iOS Simulator and Mac Catalyst: the same five C files, byte for byte, and a linked C program.
  - As a large test, that Clang compiled (in the emulator) [tcc](https://bellard.org/tcc/), a C compiler of about 100,000 lines. The result ran, built a native tcc for Linux, and that built a program that ran.
- **Documented commits.** Every change is a commit of its own that describes the cause, the fix and what was tested.

<a name="clang-on-devices"></a>
<details>
<summary>Clang 23.1.6 on the iPhone 4S</summary>

<p></p>

```
Thomass-iPhone:~ root# uname -a
Darwin Thomass-iPhone 15.6.0 Darwin Kernel Version 15.6.0: Fri Aug 19 10:37:54 PDT 2016; root:xnu-3248.61.1~1/RELEASE_ARM_S5L8940X iPhone4,1 arm N94AP Darwin
Thomass-iPhone:~ root# ./clang --version
clang version 23.1.6
Target: armv7-apple-ios8.0
Thread model: posix
InstalledDir: /private/var/root
Thomass-iPhone:~ root# echo 'int f(int a, int b) { return a * b + 3; }' > t.c
Thomass-iPhone:~ root# time ./clang -O2 -S t.c -o -
        .ios_version_min 8, 0
        .syntax unified
        .section        __TEXT,__text,regular,pure_instructions
        .globl  _f                              @ -- Begin function f
        .p2align        1
        .code   16
        .thumb_func     _f
_f:                                     @ @f
@ %bb.0:
        muls    r0, r1, r0
        adds    r0, #3
        bx      lr
                                        @ -- End function
.subsections_via_symbols

real    0m0.151s
user    0m0.134s
sys     0m0.000s
```

</details>

<details>
<summary>Clang 23.1.6 on the iPod touch 2G</summary>

<p></p>

```
iPod-touch:~/clang root# uname -a
Darwin iPod-touch 10.4.0 Darwin Kernel Version 10.4.0: Wed Oct 20 20:06:26 PDT 2010; root:xnu-1504.58.28~3/RELEASE_ARM_S5L8720X iPod2,1 arm N72AP Darwin
iPod-touch:~/clang root# sw_vers
ProductName:    iPhone OS
ProductVersion: 4.2.1
BuildVersion:   8C148
iPod-touch:~/clang root# ./clang --version
clang version 23.1.6
Target: armv6-apple-ios4.2
Thread model: posix
InstalledDir: /private/var/root/clang
iPod-touch:~/clang root# echo 'int f(int a, int b) { return a * b + 3; }' > t.c
iPod-touch:~/clang root# time ./clang -O2 -S t.c -o -
        .ios_version_min 4, 2
        .syntax unified
        .section        __TEXT,__text,regular,pure_instructions
        .globl  _f                              @ -- Begin function f
        .p2align        2
        .code   32
_f:                                     @ @f
@ %bb.0:
        mul     r0, r1, r0
        add     r0, r0, #3
        bx      lr
                                        @ -- End function
.subsections_via_symbols

real    0m0.605s
user    0m0.360s
sys     0m0.240s
```

</details>

<a name="test-numbers"></a>
<details>
<summary>Test numbers</summary>

<p></p>

| Test | Where | Result |
|---|---|---|
| C execute tests, all option sets | iPhone 4S (armv7) | 26510 of 26570 pass |
| C execute tests, `-O0` to `-Os` | emulator, armv7 | 20901 of 20916 pass |
| C execute tests, `-O0` | emulator, arm64_32 | 1806 of 1813 pass |
| `execute`, `ieee`, `builtins` | emulator, arm64 on eight platforms | 1806 pass at `-O0`, 1802 at `-O1` and `-O2`, on each |
| C execute tests, x86_64 | iOS Simulator | 9709 of 9711 pass (without `-flto`) |
| `execute`, `ieee`, `builtins`, all option sets | RK3399: arm64 (iOS, tvOS), arm64_32, armv7k, armv7, armv7s, armv6 | arm64: 26708 of 26748 pass; arm64_32: 26702 of 26748; 32-bit ARM: 26646 to 26652 of 26692 |
| `execute`, `ieee`, `builtins`, all option sets | Ryzen 9000: x86_64 on the simulators of iOS, tvOS, watchOS and visionOS, and Mac Catalyst | 26679 of 26748 pass on each; 29 of the failures are nested functions, whose trampolines the emulator cannot execute |
| The same programs, arm64 | emulator and iOS Simulator | the same result on 8326 of 8332; the other 6 print a stack address |
| `g++.dg` run tests, `g++.dg/eh` | emulator, arm64 and armv7 | about 19100 pass, 844 of 855 pass |
| libstdc++ test suite | emulator, arm64 | about 16500 results pass (several option sets) |
| `g++.dg` run tests with the shared libstdc++ | emulator, arm64 and armv7 | no test fails that passes with the static one |
| GCC's own arm64_32 tests | emulator | 321 pass, 0 fail |
| Thread-local variables, GCC and Clang mixed | macOS arm64, macOS x86_64, iOS Simulator arm64, iPhone 4S (armv7) | 60, 60, 60 and 56 of 60 pass |
| GCC's TLS execution tests (`gcc.dg/tls`, `g++.dg/tls`, aarch64 Darwin) | macOS arm64 | 324 of 324 pass |
| Emulated TLS (iOS 4.2), C and C++ | iPod touch 2G (armv6) | 9 of 9 test programs; 16 of 18 mixed programs (GCC only); the 2 failures are the destructors of the main thread, which the test's own `__cxa_thread_atexit` does not run at exit |
| Random programs (Csmith) | emulator, 10 architectures and platforms | about 24,000 programs, no miscompilation |

</details>

I could not review every change in detail, and some platforms have only run in a simulator or an emulator.  
The [notes](#known-limitations) at the end list what works differently from Clang.

</blockquote>

</details>

### Compatibility with Clang

<details>
<summary>Class and structure layouts, calls, names, type information</summary>

<blockquote>

<p></p>

This port builds on iains' work, which already follows Clang in many places on arm64.  
The changes below extend that to more cases and to the other architectures. Most of the differences come from GCC itself.

<a name="abi-differences"></a>

#### What follows Clang now

GCC and Clang handled these cases differently, so programs with objects of both compilers could get wrong values, crash or fail to link.

| What | arm64 | x86_64 | i386 |
|---|---|---|---|
| Class layout: classes that are not POD, packed and `alignas` classes, `[[no_unique_address]]`, `#pragma pack` with empty or virtual bases | ✅ | ✅ | ✅ |
| Structure layout: some bit-fields, `#pragma ms_struct`, `_Atomic` structures, `max_align_t` | ✅ | ✅ | ✅ |
| Alignment of large vectors and of some structure members | | ✅ | ✅ |
| Size and instance variables of Objective-C classes with bit-fields | ✅ | ✅ | |
| Mangled names of some template arguments | ✅ | ✅ | ✅ |
| Overridden functions with a covariant return type and an inherited virtual base | ✅ | ✅ | ✅ |
| `thread_local` and `__thread` variables: native instead of emulated | ✅ | ✅ | ✅ |
| `typeid` comparisons between dylibs and programs with libc++ | ✅ | | |
| Passing empty structures and classes | ✅ | ✅ | ✅ |
| Passing classes whose copy constructor is deleted because of a member or base | ✅ | ✅ | ✅ |
| Passing and returning structures with zero-length arrays | ✅ | ✅ | |
| Passing and returning some small vectors | ✅ | ✅ | ✅ |
| Passing homogeneous unions and over-aligned structures on the stack | ✅ | | |
| Passing and returning small `_BitInt` | ✅ | | |
| Passing structures with unnamed bit-fields, `_Atomic` members or a flexible array member | | ✅ | |
| Passing and returning unions with `long double` | | ✅ | |
| Passing and returning unions of a vector and a larger member such as an array, with AVX or AVX-512 | | ✅ | |
| Returning some structures and unions, and vectors over 16 bytes | | | ✅ |
| Converting `_Float16` to and from `float`, and from `double` | | ✅ | ✅ |

arm64_32 and 32-bit ARM are not listed, as they are new in this port.

#### Calls on arm64 (all Apple platforms, macOS included)

The port follows Clang instead of AAPCS64 where the two differ, so that objects of GCC and Clang can be linked together:

- An empty C++ class passed by value takes no register and no stack slot.
- Unnamed bit-fields do not raise the alignment of a structure.
- Structures passed on the stack get a slot rounded up to 8 bytes, and the unnamed arguments of a variadic function start at a multiple of 8 bytes.

Objects built with other GCC versions, including iains' branch, pass such arguments and structures differently. Compile them again before you link them with objects of this port.

The type information (RTTI) of most classes, enumerations and pointers is hidden and marked as not unique, as Clang does (not on arm64_32). With libc++, `typeid`, `dynamic_cast` and `catch` then work between the dylibs and programs of both compilers. A dylib that an older GCC built against libc++ must be compiled again: its type information does not match that of a new program. With libstdc++, old and new objects work together.

#### Class and structure layouts and calls (all Apple platforms)

Class layouts, structure layouts, the passing of some arguments and return values and some mangled names follow Clang 23 (see the [table](#abi-differences)).

Compile all objects again that were built with an older version of this port and share such types.

- `-fabi-version=20` or lower selects the class layout that GCC used for that version. It does not undo the other changes.
- `-fclang-abi-compat=4` follows Clang 4, the C++ ABI that the Clang of Xcode uses. The default is the ABI of current Clang, and libstdc++ and libgcc are built with the default. All objects that exchange C++ classes or templates must use the same ABI.
  - `alignof` and `_Alignof` then give the preferred alignment of a type, as in Clang 4: 8 instead of 4 for `double` on i386 and 32-bit ARM.
  - `--with-clang-abi-compat=4` at configure makes this ABI the default of the compiler and builds libstdc++ and libgcc with it.

#### `_Float16` on x86_64 (all Apple platforms)

`libgcc_s` now takes the argument of `__extendhfsf2` as an integer, as libSystem does. Compile programs and libraries again that an older GCC built and that convert `_Float16` to `float`: with the new `libgcc_s` they get wrong values.

</blockquote>

</details>

### Other changes

<details>
<summary>Fixed bugs, static libstdc++ in dylibs, 64-bit atomics on 32-bit ARM, hot/cold splitting</summary>

<blockquote>

<p></p>

#### Fixed bugs of GCC itself

These are not specific to Apple platforms, unless noted.

| Bug | Effect |
|---|---|
| IPA-SRA loads a `bool` in the caller that the function reads only on some paths | wrong code |
| Reading a `_BitInt` member of a structure in a register does not extend it | wrong values |
| aarch64: a vectorized loop after a loop with an early exit uses a destroyed mask | wrong values |
| Sibling calls in functions with SjLj exception handlers, for example in coroutines (32-bit ARM iOS) | crash after an exception |
| Objective-C messages that return floating-point values, vectors or such structures (armv7k, arm64_32) | wrong values or crash |
| `__mt_alloc` of libstdc++ uses its freed thread records at exit | crash |
| `#include <string>` with `-fgnu-tm` and C++17 (Darwin) | error |
| Extended characters in the text of `#pragma mark`, as in headers of SceneKit and Vision | error in C++ |
| A template-id without a call for a function template with a default argument after a parameter pack, such as `std::make_unique<X>` of libc++ | error |
| Explicit arguments for a template with two parameter packs before a default argument | internal compiler error |
| A system header such as one of libc++ uses an `unavailable` function or type, for example inside another `unavailable` function. Uses in your code stay errors. | error |

#### Static libstdc++ in dylibs and bundles

When a dylib or bundle links libstdc++ statically, its copy is hidden (`-load_hidden`), so that a program and a dylib loaded with `dlopen` do not share and corrupt one libstdc++ state. Each image then has its own libstdc++ state, for example its own `std::cout`. `-mno-hidden-static-libstdc++` turns this off.

#### 64-bit atomics on armv6, armv7 and armv7s

- Below iOS 7.0, libgcc provides `__atomic_*_8` (Clang does not link there). On unaligned addresses they use a lock per image, so two images that access the same unaligned object at the same time are not atomic towards each other.
- From iOS 7.0, they come from libSystem, as with Clang.
- `__sync_*_8` always come from libgcc; no libSystem has them.
- `std::atomic<double>` and `std::atomic<long long>` are aligned to 8 bytes, as in Clang.

#### Darwin

- Functions are no longer split into hot and cold parts by default (`-freorder-blocks-and-partition`), as in Clang. On x86_64 the cold part made ld64 warn about direct access to weak symbols.
- x86_64 targets up to Darwin 22 build the legacy `libgcc_s.1.dylib` only when libSystem of the SDK still exports the unwinder registration functions (`__register_frame_info` and others). The SDKs of macOS 15 and later do not, and the build failed with them.

</blockquote>

</details>

## Building

<details>
<summary>How to build GCC for the Apple platforms</summary>

<blockquote>

<p></p>

GCC is built as a cross compiler for a Darwin target, once per platform and architecture. The compiler itself is the same for all platforms; the platform comes from the deployment-target option (or its environment variable) and the SDK, or from the platform name in the target triple, and is fixed into the runtime libraries when they are built. So a GCC for iOS is a GCC for `aarch64-apple-darwin<N>` whose runtime libraries were built for iOS.

Each platform needs its own GCC, built against the SDK of that platform: the device and the simulator of a platform are different targets (different SDK, platform in `LC_BUILD_VERSION` and `TARGET_OS_*` values), even when both are arm64.

### What you need

- The SDK of each platform, from Xcode (not part of this repository). armv7 and armv7s need an iPhoneOS SDK that still has armv7 (up to iPhoneOS 11.4), armv6 one that has armv6 (up to iPhoneOS 5.1), armv7k a watchOS SDK with armv7k, arm64_32 a watchOS SDK with arm64_32.
- An assembler and a linker for the target: `as` and `ld` of Apple's cctools and ld64 (on Linux, for example from [cctools-port](https://github.com/tpoechtrager/cctools-port)), and `dsymutil`. The `as` of cctools calls Clang for arm64, so Clang must be in `PATH`.
- `ar`, `ranlib`, `nm` and `lipo` for the target.

### Targets of configure

| Platform and architecture | `--target` | With the platform name ([alternative](#platform-names-in-the-triple)) |
|---|---|---|
| arm64 (all platforms) | `aarch64-apple-darwin<N>` | `aarch64-apple-<os><version>`, `-simulator`, `-macabi` (Mac Catalyst) |
| x86_64 (simulators, Mac Catalyst) | `x86_64-apple-darwin<N>` | `x86_64-apple-<os><version>-simulator`, `x86_64-apple-ios<version>-macabi` |
| armv7 | `armv7-apple-darwin<N>` | `armv7-apple-ios<version>` |
| armv7s | `armv7s-apple-darwin<N>` | `armv7s-apple-ios<version>` |
| armv6 | `armv6-apple-darwin<N>` | `armv6-apple-ios<version>` |
| armv7k | `armv7k-apple-darwin<N>` | `armv7k-apple-watchos<version>` |
| arm64_32 | `arm64_32-apple-darwin<N>` | `arm64_32-apple-watchos<version>` |

`<os>` is `ios`, `tvos`, `watchos`, `xros` (or `visionos`) or `macos`, for example `aarch64-apple-ios15.0`.

Each target builds the runtime libraries for one architecture. For armv7 and armv7s, build two compilers.

### Example: iOS arm64

```sh
export IPHONEOS_DEPLOYMENT_TARGET=15.0
../configure \
  --target=aarch64-apple-darwin24 \
  --with-sysroot=/path/to/iPhoneOS.sdk \
  --with-as=/path/to/as --with-ld=/path/to/ld \
  --enable-languages=c,c++ \
  --enable-lto --disable-multilib --disable-nls \
  --disable-libsanitizer --disable-libstdcxx-pch \
  --prefix=/opt/gcc-ios
printf 'override EXTRA_TARGET_FLAGS += "%s" "%s"\n' \
  DARWIN_MIN_LIB_VERSION=-mios-version-min=15.0 \
  DARWIN_MIN_CRT_VERSION=-mios-version-min=15.0 >> Makefile
make && make install
```

- The environment variable of the deployment target (`IPHONEOS_DEPLOYMENT_TARGET`, `TVOS_DEPLOYMENT_TARGET`, `WATCHOS_DEPLOYMENT_TARGET`, `XROS_DEPLOYMENT_TARGET`) has to be set for the whole build, so that the runtime libraries get the platform. For a simulator, also set `SDKROOT` to the simulator SDK.
- Mac Catalyst has no such variable: pass `-mtargetos=ios<version>-macabi` in `CFLAGS_FOR_TARGET`, `CXXFLAGS_FOR_TARGET` and `LDFLAGS_FOR_TARGET`, and use the macOS SDK.
- The `EXTRA_TARGET_FLAGS` line overrides the macOS minimum versions that libgcc's Darwin makefiles add; use the option of the platform there.
- `--with-targetos=ios15.0` (not in upstream GCC) sets the platform and minimum version of the runtime libraries instead: then neither the variable, the `-mtargetos=` flags nor the `EXTRA_TARGET_FLAGS` line are needed. The default of the compiler stays that of the triple.
- `--enable-languages=c,c++,fortran` also builds gfortran, for iOS (arm64, armv7, armv7s, armv6) and the iOS Simulator (arm64, x86_64). libgfortran has `real(16)` through libquadmath on arm64 and the simulators, not on 32-bit ARM.

### Platform names in the triple

Instead of `darwin<N>`, `--target` also takes the platform names of Clang's triples (see the [table](#targets-of-configure)). The compiler then uses this platform and minimum version by default, and the tools are named after the triple (`aarch64-apple-ios15.0-gcc`). Without a version, the default minimum version is that of Clang.

```sh
../configure \
  --target=aarch64-apple-ios15.0 \
  --with-sysroot=/path/to/iPhoneOS.sdk \
  ...
make && make install
```

With such a triple, the deployment target variable, the `-mtargetos=` flags for Mac Catalyst and the `EXTRA_TARGET_FLAGS` line are not needed. `darwin<N>` remains the usual target; the platform names are an alternative for those who know them from Clang.

The compiler keeps the platform of the triple. It reads only the deployment target variable of this platform (a simulator that of its device), and that variable only sets the version. `MACOSX_DEPLOYMENT_TARGET`, the variables of other platforms and a simulator SDK in `SDKROOT` or `-isysroot` do not change the platform. Clang ignores all of these variables with such a triple.

### 32-bit ARM

- Build the runtime libraries for the oldest iOS they should run on: iOS 6.0 for armv7 and armv7s, iOS 4.2 for armv6 (`IPHONEOS_DEPLOYMENT_TARGET`), watchOS 2.0 for armv7k.
- The SDKs declare functions that old iOS versions do not have, and configure finds them. Below iOS 8.0, pass `glibcxx_cv_openat=no glibcxx_cv_unlinkat=no glibcxx_cv_fdopendir=no glibcxx_cv_fchmodat=no`, below iOS 11.0 `glibcxx_cv_utimensat=no`, and below iOS 10.0 `ac_cv_func_clock_gettime=no ac_cv_func_getentropy=no ac_cv_func_mkostemp=no` in the environment of the build.
- Use `--enable-shared` and set `AR_FOR_TARGET`, `RANLIB_FOR_TARGET`, `NM_FOR_TARGET`, `LIPO_FOR_TARGET` and `--with-dsymutil=` to the tools of the architecture.
- iOS 4.2 has no `@rpath`. For armv6, give the installed dylibs an install name with `@loader_path/` (`install_name_tool -id`).

### arm64_32

- The arm64 compiler also compiles for arm64_32 with `-arch arm64_32` (or `-mabi=ilp32`), which every compile and link needs, as with Clang. The platform is then watchOS unless another is named.
- Its runtime libraries come from a build with `--with-prebuilt-gcc-build`, see [Libraries for further platforms](#libraries-for-further-platforms). A GCC of its own (`--target=arm64_32-apple-darwin<N>`, with `WATCHOS_DEPLOYMENT_TARGET` and the `EXTRA_TARGET_FLAGS` line as for arm64) works too.
- Use `--enable-shared` and set `AR_FOR_TARGET`, `RANLIB_FOR_TARGET`, `NM_FOR_TARGET`, `LIPO_FOR_TARGET` and `--with-dsymutil=` as for 32-bit ARM.
- For ILP32 the driver adds `-fdwarf2-cfi-asm`, so the assembler writes the unwind tables. ld64 rejects the relocations of those that GCC writes itself in shared libraries of arm64_32.

### Libraries for further platforms

The compiler is the same for all platforms of one architecture. With `--with-prebuilt-gcc-build` (not in upstream GCC), a build compiles only the runtime libraries and takes the compiler from another build tree. So build one compiler per architecture and keep its build tree:

```sh
mkdir ios && cd ios
../gcc/configure \
  --target=aarch64-apple-darwin24 \
  --with-sysroot=/path/to/iPhoneOS.sdk \
  --with-as=/path/to/as --with-ld=/path/to/ld \
  --enable-languages=c,c++ \
  --enable-lto --disable-multilib --disable-nls \
  --disable-libsanitizer --disable-libstdcxx-pch \
  --prefix=/opt/gcc-ios
make all-gcc && make install-gcc
cd ..
```

Then configure each further platform with its SDK. `$H` is the build tree of the compiler, as an absolute path. Give the same `--with-as`, `--with-ld` and `--with-dsymutil` paths as for the compiler, which has them built in. `--with-targetos` (not in upstream GCC) sets the platform and minimum version of the libraries, in the form of `-mtargetos=`. The libraries get the default of `-fclang-abi-compat` of the compiler, and a `--with-clang-abi-compat` (not in upstream GCC) with another value stops the build:

```sh
H=$PWD/ios
mkdir tvos && cd tvos
../gcc/configure \
  --target=aarch64-apple-darwin24 \
  --with-sysroot=/path/to/AppleTVOS.sdk \
  --with-as=/path/to/as --with-ld=/path/to/ld \
  --enable-languages=c,c++ \
  --enable-lto --disable-multilib --disable-nls \
  --disable-libsanitizer --disable-libstdcxx-pch \
  --prefix=/opt/gcc-tvos \
  --with-prebuilt-gcc-build=$H \
  --with-targetos=tvos15.0
make all-target
```

Install them into a copy of the installed compiler, from which the files of its own platform are removed:

```sh
T=aarch64-apple-darwin24
cp -a /opt/gcc-ios /opt/gcc-tvos
rm -rf /opt/gcc-tvos/lib/gcc/$T /opt/gcc-tvos/$T
make install-target install-gcc-headers
```

This also removes the headers for GCC plugins (`lib/gcc/$T/<version>/plugin`), which a new installation of the libraries does not bring back.

`/opt/gcc-tvos` is then a GCC for tvOS. Pass the platform and the SDK when you use it, because the default of the compiler does not change:

```sh
/opt/gcc-tvos/bin/$T-g++ -mtargetos=tvos15.0 --sysroot=/path/to/AppleTVOS.sdk hello.cc
```

The 32-bit ARM libraries can all come from one armv7 compiler, the arm64_32 libraries from the arm64 compiler. Keep `--target` of the architecture of the libraries, because libgcc chooses its files by it, and give the options that make the compiler like the one of that target:

| `--target` | `--with-prebuilt-gcc-flags` | `--with-targetos` |
|---|---|---|
| `armv6-apple-darwin<N>` | `"-march=armv6k+fp -mtune=arm1176jzf-s -marm"` | `ios4.2` |
| `armv7s-apple-darwin<N>` | `"-mcpu=swift"` | `ios6.0` |
| `armv7k-apple-darwin<N>` | `"-mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -mabi=aapcs16"` | `watchos2.0` |
| `arm64_32-apple-darwin<N>` | `"-arch arm64_32"` | `watchos8.0` |

The other settings of the sections on [32-bit ARM](#32-bit-arm) and [arm64_32](#arm64_32) apply as well. With another `--target` than the compiler's, the tools of that target must be in `PATH`: without its `otool`, the check stops with "auto-host.h differs".

The compiler looks for the libraries under its own target name. Where `--target` of the libraries differs from that of the compiler, as here, rename the directories after the installation (here for armv7k; for arm64_32, `B=aarch64-apple-darwin24 T=arm64_32-apple-darwin24`). Then pass the compiler the options of the table as well, the platform as `-mtargetos=`:

```sh
B=armv7-apple-darwin24 T=armv7k-apple-darwin24 P=/opt/gcc-armv7k
V=$($P/bin/$B-gcc -dumpfullversion)
mv $P/lib/gcc/$T $P/lib/gcc/$B
mv $P/$T $P/$B
mv $P/$B/include/c++/$V/$T $P/$B/include/c++/$V/$B
```

</blockquote>

</details>

## Options

<details>
<summary>Deployment target and other options</summary>

<blockquote>

<p></p>

They have the same names and meaning as in Clang.

| Option | Aliases | Environment variable |
|---|---|---|
| `-mios-version-min=` | `-miphoneos-version-min=` | `IPHONEOS_DEPLOYMENT_TARGET` |
| `-mios-simulator-version-min=` | `-miphonesimulator-version-min=` | `IPHONEOS_DEPLOYMENT_TARGET` with a simulator SDK |
| `-mtvos-version-min=` | `-mappletvos-version-min=` | `TVOS_DEPLOYMENT_TARGET` |
| `-mtvos-simulator-version-min=` | `-mappletvsimulator-version-min=` | `TVOS_DEPLOYMENT_TARGET` with a simulator SDK |
| `-mwatchos-version-min=` | | `WATCHOS_DEPLOYMENT_TARGET` |
| `-mwatchos-simulator-version-min=` | `-mwatchsimulator-version-min=` | `WATCHOS_DEPLOYMENT_TARGET` with a simulator SDK |
| `-mtargetos=<os><version>[-simulator\|-macabi]` | | `XROS_DEPLOYMENT_TARGET` for visionOS |
| `-mmacos-version-min=` | (alias of `-mmacosx-version-min=`) | |
| `-fapplication-extension` | | |
| `-arch armv6`, `-arch armv7`, `-arch armv7s`, `-arch armv7k` | `-march=armv7s` | |

`-mtargetos=` takes `macos`, `ios`, `tvos`, `watchos` and `xros` (or `visionos`). As in Clang, it is the only option for visionOS and Mac Catalyst.

The default deployment targets are [below](#default-deployment-targets).

As Clang does, GCC predefines the `TARGET_OS_*` macros of the target, so `TargetConditionals.h` gives the right platform, Mac Catalyst included. `-fno-define-target-os-macros` turns this off.

Options of the port that Clang does not have (workarounds):

- `-mno-hidden-static-libstdc++` turns off the hidden link of a static libstdc++ into a dylib or bundle, see [below](#static-libstdc-in-dylibs-and-bundles).

</blockquote>

</details>

<details>
<summary>CPUs: accepted names and defaults</summary>

<p></p>

All names that Clang 23 has for the Apple CPUs are accepted: `apple-a7` to `apple-a19`, `apple-s4` to `apple-s10`, `cyclone` and, for armv7s, `swift`. They select the instructions of the CPU. As for the existing `apple-m1` to `apple-m5`, GCC uses generic tuning for the arm64 CPUs.

The defaults:

| Target | GCC | Clang 23 |
|---|---|---|
| iOS armv7 | `-march=armv7-a+simd -mtune=cortex-a8` | `generic` |
| iOS armv6 | `-march=armv6k+fp -mtune=arm1176jzf-s` | `mpcore` |
| iOS armv7s | `swift` (tuned as `cortex-a15`) | `swift` |
| watchOS armv7k | `cortex-a7` | `cortex-a7` |
| iOS arm64 | `apple-a7`, `apple-a10` (iOS 18) or `apple-a12` (iOS 26), depending on the minimum version | the same |
| tvOS arm64 | `apple-a7` | `apple-a7` |
| watchOS arm64 | `apple-s9` | `apple-s9` |
| watchOS arm64_32 | `apple-s4`, `apple-s6` (watchOS 26) | the same |
| visionOS arm64 | `apple-a12` | `apple-a12` |
| iOS, tvOS, watchOS, visionOS simulators arm64 | `apple-m1` | `apple-m1` |
| macOS, Mac Catalyst arm64 | `apple-m1` (unchanged) | `apple-m1` |
| x86_64 simulators, Mac Catalyst | `-mtune=core2` (unchanged) | `core2` |

`-mcpu=` and `-march=` override the default. armv7s includes the hardware divide instructions, VFPv4 and NEON.

</details>

<details>
<summary>Default deployment targets</summary>

<p></p>

### Default deployment targets

Without a version option, environment variable or version in the target triple, GCC uses a fixed low minimum per target, or the version of the SDK if that is lower. Clang always uses the version of the SDK. The OSXCross wrapper always passes a version.

| Target | Default |
|---|---|
| iOS arm64 | iOS 7.0 |
| iOS armv7, armv7s | iOS 6.0 |
| iOS armv6 | iOS 4.2 |
| tvOS | tvOS 9.0 |
| watchOS | watchOS 2.0 |
| watchOS arm64_32 | watchOS 5.0 |
| visionOS | visionOS 1.0 |
| Mac Catalyst | 13.1 |
| iOS and tvOS Simulator arm64 | 14.0 |
| iOS Simulator x86_64 | 7.0 |

A version in the triple, as in `aarch64-apple-ios15.0`, replaces the default. The options and environment variables replace both.

</details>

<a name="known-limitations"></a>

## Good to know

<details>
<summary>Details</summary>

<p></p>

- Native Darwin TLS (`__thread`, `thread_local`) is ABI-compatible with Clang, including `_ZTW` wrappers, their calling convention and destructor registration via `_tlv_atexit`.
  - Minimum deployment targets: macOS 10.7, iOS 8 (9 on 32-bit ARM and in the Simulator, 10 in the i386 Simulator), tvOS 8 and watchOS 2.
  - Emulated TLS: GCC falls back to emulation with a warning (`-Wemulated-tls`) on older targets. Clang rejects TLS there even with `-femulated-tls`, except in the iOS Simulator 8, where it emits thread-local variables that ld64 rejects on x86_64. GCC supports this flag on all targets. Emulated variables cannot be shared with Clang's native TLS and have no DWARF location. Code built with `-femulated-tls` links against a libstdc++ with native TLS and the reverse, also when it uses `std::call_once`.
  - DWARF: Native TLS uses the same location expression as Clang (`DW_OP_const8u` or `DW_OP_const4u` with the descriptor address, followed by `DW_OP_form_tls_address`). Verified with `llvm-dwarfdump` and `dsymutil`, without debugger testing.
- `__attribute__ ((alias ("f")))`, which makes a second name for the function `f`, is not supported, also not together with `weak`.
- Profiling with `-pg` (gprof) does not work.
- Blocks: there is no ARC and no `__weak`, as GCC has no ARC. Some type signatures differ from Clang.
- `dsymutil` of LLVM 23 writes an empty dSYM for some C++ lambdas compiled by GCC: use `dsymutil --linker classic`, or `dsymutil` of LLVM 21.
- armv6: iOS 4.2 does not support `@rpath`, so the shared runtime libraries are linked with `@loader_path` and have to be next to the program (or get another install name with `install_name_tool`).

</details>

## Upstream GCC

This port was written with LLMs (mainly Claude). Please do not submit these patches to upstream GCC.  
GCC [does not accept](https://forge.sourceware.org/redi/gcc-wwwdocs/commit/4d0793a6a14bf9bfe9e92ac1599840780355199d) significant contributions that contain LLM-generated code or are derived from it.  
This also applies to reworked versions of these patches.

## Trademarks

This project is not affiliated with or endorsed by Apple Inc. Apple, iOS, tvOS, watchOS, visionOS, Mac Catalyst and macOS are trademarks of Apple Inc.
