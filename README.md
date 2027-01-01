# GCC 17 for iOS, tvOS, watchOS, visionOS and Mac Catalyst

> [!WARNING]
> **This is the development branch. Use [GCC 16.x](https://github.com/tpoechtrager/gcc-apple-platforms/tree/gcc-16-2-apple-platforms) instead.**
>
> GCC 17 is still in development, and the port for GCC 16 has been tested much more.  
> See [Status](#status) for what has been checked with GCC 17.

This fork brings GCC from macOS to the other Apple platforms. It is not part of the GCC project.

It is based on the [arm64 Darwin branch](https://github.com/iains/gcc-darwin-arm64) (`master-wip-apple-si`) of **[Iain Sandoe (iains)](https://github.com/iains)**, whose arm64 port for macOS made it possible.

On top of that, this fork adds:

- **A backend for 32-bit ARM Mach-O**: armv6, armv7, armv7s and armv7k. GCC never had one.
- **arm64_32** of the Apple Watch Series 4 to 8: arm64 with 32-bit pointers.
- **arm64 calls and structure layouts as in Clang**, also on macOS ([details](#compatibility-with-clang)).
- **Clang-compatible blocks** (`-fblocks`) in C, C++ and Objective-C.
  - ABI-compatible with Clang. Supports libdispatch (`dispatch_async`, ...), libc (`qsort_b`, ...), CoreFoundation and CoreAudio.
  - Foundation, AppKit, Security, Network and XPC remain unsupported due to other GCC limitations (Objective-C generics, Clang attributes).
  - Enabled by default on Apple platforms. Other systems require a blocks runtime (`-fblocks -lBlocksRuntime`).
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

Not supported:

| Architecture | Used by | Why |
|---|---|---|
| arm64e | system code of iOS and macOS | pointer authentication ABI; GCC does not support it |

- **[Detailed status](#status)**: what works and where it was tested
- **[Building](#building)**
- **[Options](#options)**

The general GCC README is in [README](README), iains' notes on his GCC 16 branch in [README.iains.md](README.iains.md).

## Status

<details>
<summary>What has been checked with GCC 17</summary>

<blockquote>

<p></p>

**Cross compilers built on Linux**

- **Built, with runtime libraries**: arm64 and x86_64 for macOS, i386, arm64_32 and armv7k for watchOS, armv6 and armv7 for iOS.
- **GCC's test suites** (gcc, g++, objc, obj-c++, libstdc++) for all of these targets, for i386 only parts of them, run with [macho-run](https://github.com/tpoechtrager/osxcross-tools/tree/master/macho-run), an emulator for Linux. Programs run either on the CPU emulation of [Unicorn](https://www.unicorn-engine.org/) or directly on an ARMv8 or x86_64 Linux host.  
  The failures were compared with GCC 16 and, for arm64 and x86_64, with iains' branch: none of them comes from this port.
- **Clang 23** is the reference: layouts, calls and thread-local variables were compared, and mixed programs of GCC and Clang objects were run in the emulator.

**On an M1 MacBook with macOS 27**

- **Native build** for arm64: a bootstrap in three stages, whose comparison succeeds.
- **GCC's test suites** (gcc, g++, objc, obj-c++, libstdc++, libatomic, libitm): no failure that comes from this port. A few small fixes made afterwards were only tested with the cross compilers.
- **Mixed programs** of GCC and Apple Clang objects, for arm64 and for x86_64 under Rosetta: calls, blocks, typeinfo, thread-local variables and C++ exceptions.

Not checked with GCC 17:

- Nothing has run on an iPhone, iPod, Apple Watch or in a simulator of Xcode.
- The runtime libraries for arm64 on iOS and watchOS, for tvOS, visionOS, the simulators, Mac Catalyst and armv7s.
- Fortran.
- A native build of GCC for x86_64.

Known problem: the libc++ headers of the macOS 27 SDK need `-Wno-invalid-specialization` with GCC 17.

The emulator tests the generated code, not the dynamic linker and the system libraries of Apple.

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

The port follows Clang instead of AAPCS64 where the two differ, so that objects of GCC and Clang can be linked together. One example: an empty C++ class passed by value takes no register and no stack slot.

Objects built with other GCC versions, including iains' branch, pass such arguments and structures differently. Compile them again before you link them with objects of this port.

The type information (RTTI) of most classes, enumerations and pointers is hidden and marked as not unique, as Clang does (not on arm64_32). With libc++, `typeid`, `dynamic_cast` and `catch` then work between the dylibs and programs of both compilers. A dylib that an older GCC built against libc++ must be compiled again: its type information does not match that of a new program. With libstdc++, old and new objects work together.

#### Class and structure layouts and calls (all Apple platforms)

Class layouts, structure layouts, the passing of some arguments and return values and some mangled names follow Clang 23 (see the [table](#abi-differences)).

Compile all objects again that were built with an older GCC and share such types.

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
| Sibling calls in functions with SjLj exception handlers, for example in coroutines (32-bit ARM iOS) | crash after an exception |
| Objective-C messages that return floating-point values, vectors or such structures (armv7k, arm64_32) | wrong values or crash |
| `__mt_alloc` of libstdc++ uses its freed thread records at exit | crash |
| `#include <string>` with `-fgnu-tm` and C++17 (Darwin) | error |
| Extended characters in the text of `#pragma mark`, as in headers of SceneKit and Vision | error in C++ |
| The vectorizer splits a strided access into other types than it analyzed | internal compiler error |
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

- `-flto` with `-g`: `dsymutil` of LLVM 23 cannot read the debug information of some programs. It prints `Recursive dependence` but still returns success, and the `.dSYM` then lacks the debug information. `dsymutil --linker=classic` works.
- OpenMP on 32-bit ARM: libgomp uses `_NSGetEnviron`, which the iOS SDKs of that time export but do not declare, so it is a private symbol there.
- Pointers to nested functions: iOS does not allow code that is made at run time, so libgcc contains a page of finished trampolines that it maps with `vm_remap`, as libffi does.
- A thread-local variable with an alignment above 16 bytes does not get it at run time, with Clang too.
- Native Darwin TLS (`__thread`, `thread_local`) is ABI-compatible with Clang, including `_ZTW` wrappers, their calling convention and destructor registration via `_tlv_atexit`.
  - Minimum deployment targets: macOS 10.7, iOS 8 (9 on 32-bit ARM and in the Simulator, 10 in the i386 Simulator), tvOS 8 and watchOS 2.
  - Emulated TLS: GCC falls back to emulation with a warning (`-Wemulated-tls`) on older targets. Clang rejects TLS there even with `-femulated-tls`, except in the iOS Simulator 8, where it emits thread-local variables that ld64 rejects on x86_64. GCC supports this flag on all targets. Emulated variables cannot be shared with Clang's native TLS and have no DWARF location. Code built with `-femulated-tls` links against a libstdc++ with native TLS and the reverse, also when it uses `std::call_once`.
  - DWARF: Native TLS uses the same location expression as Clang (`DW_OP_const8u` or `DW_OP_const4u` with the descriptor address, followed by `DW_OP_form_tls_address`). Verified with `llvm-dwarfdump` and `dsymutil`, without debugger testing.
- `__attribute__ ((alias ("f")))`, which makes a second name for the function `f`, is not supported, also not together with `weak`.
- Profiling with `-pg` (gprof) does not work.
- Blocks: there is no ARC and no `__weak`, as GCC has no ARC. Some type signatures and block layouts differ from Clang.
- `dsymutil` of LLVM 23 writes an empty dSYM for some C++ lambdas compiled by GCC: use `dsymutil --linker classic`, or `dsymutil` of LLVM 21.
- armv6: iOS 4.2 does not support `@rpath`, so the shared runtime libraries are linked with `@loader_path` and have to be next to the program (or get another install name with `install_name_tool`).

</details>

## Upstream GCC

This port was written with LLMs (mainly Claude). Please do not submit these patches to upstream GCC.  
GCC [does not accept](https://forge.sourceware.org/redi/gcc-wwwdocs/commit/4d0793a6a14bf9bfe9e92ac1599840780355199d) significant contributions that contain LLM-generated code or are derived from it.  
This also applies to reworked versions of these patches.

## Trademarks

This project is not affiliated with or endorsed by Apple Inc. Apple, iOS, tvOS, watchOS, visionOS, Mac Catalyst and macOS are trademarks of Apple Inc.
