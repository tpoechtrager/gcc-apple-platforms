# GCC 17 for iOS, tvOS, watchOS, visionOS and Mac Catalyst

> [!IMPORTANT]
> **This port was written by LLMs (mainly Claude). Do not submit these patches to upstream GCC.**
>
> GCC [does not accept](https://forge.sourceware.org/redi/gcc-wwwdocs/commit/4d0793a6a14bf9bfe9e92ac1599840780355199d) significant contributions that contain LLM-generated code or are derived from it.  
> This also applies to reworked versions of these patches.

This fork brings GCC from macOS to the other Apple platforms. It is not part of the GCC project.

It is based on the [arm64 Darwin branch](https://github.com/iains/gcc-darwin-arm64) (`master-wip-apple-si`) of **[Iain Sandoe (iains)](https://github.com/iains)**, whose arm64 port for macOS made it possible.

GCC 17 is still in development, and this port is newer than [the one for GCC 16](https://github.com/tpoechtrager/gcc-apple-platforms/tree/gcc-16-2-apple-platforms), which has been tested much more. See [Status](#status) for what has been checked with GCC 17.

On top of that, this fork adds:

- **A backend for 32-bit ARM Mach-O**: armv6, armv7, armv7s and armv7k. GCC never had one.
- **arm64_32** of the Apple Watch Series 4 to 8: arm64 with 32-bit pointers.
- **arm64 calls and structure layouts as in Clang**, also on macOS ([ABI differences](#differences-from-iains-branch-and-from-older-gcc) to iains' branch).
- **Clang-compatible blocks** (`-fblocks`) in C, C++ and Objective-C.
  - ABI-compatible with Clang. Supports libdispatch (`dispatch_async`, ...), libc (`qsort_b`, ...), CoreFoundation and CoreAudio.
  - Foundation, AppKit, Security, Network and XPC remain unsupported due to other GCC limitations (Objective-C generics, Clang attributes).
  - Enabled by default on Apple platforms. Other systems require a blocks runtime (`-fblocks -lBlocksRuntime`).
- **Native Darwin TLS** (`__thread`, `thread_local`) on all architectures.
  - ABI-compatible with Clang, including `_ZTW` wrappers, `_tlv_atexit` and DWARF locations.
  - Older deployment targets (macOS < 10.7, iOS < 8 or < 9 on 32-bit ARM) fall back to emulated TLS with a warning instead of Clang's error.
  - Supports `-femulated-tls` and `-fno-emulated-tls`.

Targets of the port, in C and C++:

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

Not all of them have been built with GCC 17, see [Status](#status).

Not supported:

| Architecture | Used by | Why |
|---|---|---|
| arm64e | system code of iOS and macOS | pointer authentication ABI; GCC does not support it |

- **[Detailed status](#status)**: what works and where it was tested
- **[Building](#building)**
- **[Options](#options)**

The general GCC README is in [README](README), iains' notes on his GCC 16 branch in [README.iains.md](README.iains.md).

## Ported by AI? Hm...

A compiler port written by an AI sounds like something that cannot work. The work on the GCC 16 port followed strict rules: a lot of tests, a test for every fix and Clang as the reference for the ABI. How that was done, and the results, are in the [README of the GCC 16 port](https://github.com/tpoechtrager/gcc-apple-platforms/tree/gcc-16-2-apple-platforms). Those results do not carry over to GCC 17.

## Status

<details>
<summary>What has been checked with GCC 17</summary>

<blockquote>

<p></p>

**Cross compilers built on Linux**

- **Built, with runtime libraries**: arm64 and x86_64 for macOS, i386, arm64_32 and armv7k for watchOS, armv6 and armv7 for iOS.
- **GCC's test suites** (gcc, g++, objc, obj-c++, libstdc++) for all of these targets, for i386 only parts of them, run with macho-run, an emulator for Linux that is not part of this repository. Programs run either on the CPU emulation of [Unicorn](https://www.unicorn-engine.org/) or directly on an ARMv8 or x86_64 Linux host.  
  The failures were compared with GCC 16 and, for arm64 and x86_64, with iains' branch: none of them comes from this port.
- **Clang 23** is the reference: layouts, calls and thread-local variables were compared, and mixed programs of GCC and Clang objects were run in the emulator.

**On an M1 MacBook with macOS 27**

- **Native build** for arm64: a bootstrap in three stages, whose comparison succeeds.
- **GCC's test suites** (gcc, g++, objc, obj-c++, libstdc++, libatomic, libitm): no failure that comes from this port. A few small fixes made afterwards were only tested with the cross compilers.
- **Mixed programs** of GCC and Apple Clang objects, for arm64 and for x86_64 under Rosetta: calls, blocks, typeinfo, thread-local variables and C++ exceptions. Exceptions through frames of Clang need `-mcompact-unwind`, see [Good to know](#good-to-know).

Not checked with GCC 17:

- Nothing has run on an iPhone, iPod, Apple Watch or in a simulator of Xcode.
- The runtime libraries for tvOS, visionOS, the simulators, Mac Catalyst and armv7s.
- Fortran.
- A native build of GCC for x86_64.

Known problem: the libc++ headers of the macOS 27 SDK need `-Wno-invalid-specialization` with GCC 17.

The emulator tests the generated code, not the dynamic linker and the system libraries of Apple.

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
- `--enable-languages=c,c++,fortran` also builds gfortran. It has not been tested with GCC 17.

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

- Build it as a GCC of its own (`--target=arm64_32-apple-darwin<N>`) against the watchOS SDK, with `WATCHOS_DEPLOYMENT_TARGET` and the `EXTRA_TARGET_FLAGS` line as for arm64.
- Use `--enable-shared` and set `AR_FOR_TARGET`, `RANLIB_FOR_TARGET`, `NM_FOR_TARGET`, `LIPO_FOR_TARGET` and `--with-dsymutil=` as for 32-bit ARM.
- configure checks the CFI directives of the assembler with GNU `objdump`, which cannot read Mach-O objects. GCC then writes the unwind tables itself, and ld64 rejects their relocations in the shared libraries of arm64_32. Check that the assembler encodes a large CFI advance (`llvm-dwarfdump --eh-frame` on an object of the test in `gcc/configure.ac`) and pass `gcc_cv_as_cfi_advance_working=yes gcc_cv_objdump=llvm-objdump` in the environment of the build.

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

- `-mcompact-unwind` keeps the compact unwind information of the objects at link time. C++ exceptions through Clang frames need it.
- `-mno-hidden-static-libstdc++` turns off the hidden link of a static libstdc++ into a dylib or bundle, see [below](#static-libstdc-in-dylibs-and-bundles).


</blockquote>

</details>

<details>
<summary>CPUs: accepted names and defaults</summary>

<p></p>

All names that Clang 23 has for the Apple CPUs are accepted: `apple-a7` to `apple-a19`, `apple-s4` to `apple-s10`, `cyclone` and, for armv7s, `swift`. They select the instructions of the CPU. As for `apple-m1` to `apple-m6`, GCC uses generic tuning for the arm64 CPUs.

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
| watchOS arm64_32 | watchOS 2.0 |
| visionOS | visionOS 1.0 |
| Mac Catalyst | 13.1 |
| iOS and tvOS Simulator arm64 | 14.0 |
| iOS Simulator x86_64 | 7.0 |

A version in the triple, as in `aarch64-apple-ios15.0`, replaces the default. The options and environment variables replace both.

</details>

## Differences from iains' branch and from older GCC

<details>
<summary>ABI changes, static libstdc++ in dylibs, 64-bit atomics on 32-bit ARM, hot/cold splitting</summary>

<blockquote>

<p></p>

### ABI changes on arm64 (all Apple platforms, macOS included)

The port follows Clang instead of AAPCS64 where the two differ, so that objects of GCC and Clang can be linked together. iains' branch already does so in several places. This fork changes more of them, for example: an empty C++ class passed by value takes no register and no stack slot.

This breaks the ABI towards iains' branch and older GCC for such arguments and structures. Do not mix objects of both that pass them.

### Class and structure layouts and calls (all Apple platforms)

Class layouts, structure layouts, the passing of some arguments and return values and some mangled names follow Clang 23 too. Among the affected types are classes that are not POD, packed and `alignas` classes, `[[no_unique_address]]` members, `#pragma pack` with empty or virtual bases, some bit-fields, `#pragma ms_struct`, `_Atomic` structures, `max_align_t`, some `_BitInt`, vector and homogeneous aggregate arguments, and, on i386, some structure and vector return values.

Compile all objects again that were built with an older GCC and share such types.

- `-fabi-version=20` or lower selects the class layout that GCC used for that version. It does not undo the other changes.
- `-fclang-abi-compat=4` follows Clang 4, the C++ ABI that the Clang of Xcode uses. The default is the ABI of current Clang, and libstdc++ and libgcc are built with the default. All objects that exchange C++ classes or templates must use the same ABI.

### Static libstdc++ in dylibs and bundles

When a dylib or bundle links libstdc++ statically, its copy is hidden (`-load_hidden`), so that a program and a dylib loaded with `dlopen` do not share and corrupt one libstdc++ state. Each image then has its own libstdc++ state, for example its own `std::cout`. `-mno-hidden-static-libstdc++` turns this off.

### 64-bit atomics on armv6, armv7 and armv7s

- Below iOS 7.0, libgcc provides `__atomic_*_8` (Clang does not link there). On unaligned addresses they use a lock per image, so two images that access the same unaligned object at the same time are not atomic towards each other.
- From iOS 7.0, they come from libSystem, as with Clang.
- `__sync_*_8` always come from libgcc; no libSystem has them.
- `std::atomic<double>` and `std::atomic<long long>` are aligned to 8 bytes, as in Clang.

### Other changes on Darwin

- Functions are no longer split into hot and cold parts by default (`-freorder-blocks-and-partition`), as in Clang. On x86_64 the cold part made ld64 warn about direct access to weak symbols.
- x86_64 targets up to Darwin 22 build the legacy `libgcc_s.1.dylib` only when libSystem of the SDK still exports the unwinder registration functions (`__register_frame_info` and others). The SDKs of macOS 15 and later do not, and the build failed with them.


</blockquote>

</details>

## How it came about

<details>
<summary>From arm64 to an iPod touch from 2008</summary>

<blockquote>

<p></p>

This is the story of the GCC 16 port, on which this branch is built.

It started as a side quest. I had wondered for quite a while whether this was possible and whether I should give it a try, but I was sure it would not work out.

I planned the work together with Claude, in stages with test runs after each one, and decided what came next. Claude Opus 5.5 split the stages into tasks for subagents, which wrote the code and ran the tests, and reviewed their results.

### arm64 and the other platforms

First came iOS on arm64. Thanks to iains' arm64 backend, the code generation needed almost no changes, and all test programs passed in the iOS Simulator (arm64 and x86_64) right away. tvOS, watchOS, visionOS and Mac Catalyst use the same code generation, so they were mostly a matter of versions, options and SDKs.

### armv7 and armv7s

Next were armv7 and armv7s, and this time I was sure nothing usable would come out: GCC did not have a 32-bit ARM backend for Darwin at all.

I let Claude work overnight, and the next day there was a working backend. I could not believe it. But what came next was even harder to believe: I built Clang 23.1.6 with it, and everything compiled on the first try; only the final link needed a small fix in GCC. Copied to an iPhone 4S (iOS 9.3.5), it ran right away and compiles C and C++ there:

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

### armv6

armv6, the architecture of the first iPhone, followed a few hours later. An iPod touch 2G (iOS 4.2.1) from 2008:

```
Hello World from GCC 16.1.0 on iPod2,1 (Darwin 10.4.0)!
Hello World from C++ and GCC 16.1.0
exceptions work
```

Clang 23.1.6 for armv6 needed only three workarounds for the iOS 4.2 SDK (`O_CLOEXEC`, `strnlen`, `<pthread/qos.h>`), and it runs too: a 113 MB binary on a device with 128 MB of RAM.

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

### armv7k

After that, only one 32-bit architecture was left: armv7k of the first Apple Watches. It has an ABI of its own, with hard-float calls and DWARF exceptions instead of SjLj. I let Claude port that one as well. There is no such watch here, so it has only run in the emulator.

### OpenMP, transactions and nested functions

To do some other things besides backend stuff, I let it work on:

- **OpenMP**: `#pragma omp parallel for` spreads a loop over threads; even the iPhone 4S has two cores.
- **Transactional memory (libitm)**: `__transaction_atomic { ... }` changes shared data without locks.
- **Pointers to nested functions** (GNU C): they normally need code created at run time, which iOS does not allow, so libgcc uses a page of prebuilt trampolines.

### arm64_32

The end? Not yet. One architecture was still missing: arm64_32 of the Apple Watch Series 4 to 8. For this one, I gave Codex a try, with GPT-6.3-Astra as the orchestrator. There is no such watch here either, so it has only run in the emulator. Nearly all of GCC's C execute tests pass there, and C++ programs with exceptions and iostream run with libstdc++ linked statically.

### At last, an honest statement

To be clear about this: I could not have done this without AI, nor without @iains' phenomenal work. While working with AI, I tried my best to make sure the implementation is proper and works well.

</blockquote>

</details>

<a name="known-limitations"></a>

## Good to know

<details>
<summary>Details</summary>

<p></p>

- `-flto` with `-g`: `dsymutil` of LLVM 23 cannot read the debug information of some programs. It prints `Recursive dependence` but still returns success, and the `.dSYM` then lacks the debug information. `dsymutil --linker=classic` works.
- OpenMP on 32-bit ARM: libgomp uses `_NSGetEnviron`, which the iOS SDKs of that time export but do not declare, so it is a private symbol there.
- Pointers to nested functions: iOS does not allow code that is made at run time, so libgcc contains a page of finished trampolines that it maps with `vm_remap`, as libffi does.
- A thread-local variable with an alignment above 16 bytes does not get it at run time, with Clang too.

- Native Darwin TLS (`__thread`, `thread_local`) is ABI-compatible with Clang, including `_ZTW` wrappers, their calling convention and destructor registration via `_tlv_atexit`.
  - Minimum deployment targets: macOS 10.7, iOS 8 (9 on 32-bit ARM, 10 on the i386 Simulator), tvOS 8 and watchOS 2.
  - Emulated TLS: GCC falls back to emulation with a warning (`-Wemulated-tls`) on older targets. Clang rejects TLS there even with `-femulated-tls`. GCC supports this flag on all targets. Emulated variables cannot be shared with Clang's native TLS and have no DWARF location. Code built with `-femulated-tls` links against a libstdc++ with native TLS and the reverse, also when it uses `std::call_once`.
  - DWARF: Native TLS uses the same location expression as Clang (`DW_OP_const8u` or `DW_OP_const4u` with the descriptor address, followed by `DW_OP_form_tls_address`). Verified with `llvm-dwarfdump` and `dsymutil`, without debugger testing.
- `__attribute__ ((alias ("f")))`, which makes a second name for the function `f`, works on arm64 only together with `weak`, and not at all on 32-bit ARM.
- Profiling with `-pg` (gprof) does not work.
- Blocks: there is no ARC and no `__weak`, as GCC has no ARC. Some type signatures and block layouts differ from Clang.
- C++ exceptions through frames compiled by Clang need `-mcompact-unwind` when `g++` links, or link with `clang++`.
- `dsymutil` of LLVM 23 writes an empty dSYM for some C++ lambdas compiled by GCC: use `dsymutil --linker classic`, or `dsymutil` of LLVM 21.
- armv6: iOS 4.2 does not support `@rpath`, so the shared runtime libraries are linked with `@loader_path` and have to be next to the program (or get another install name with `install_name_tool`).

</details>

## Trademarks

This project is not affiliated with or endorsed by Apple Inc. Apple, iOS, tvOS, watchOS, visionOS, Mac Catalyst and macOS are trademarks of Apple Inc.
