# Xcode's clang and ld

macho-emu runs `clang` and `ld` from Xcode and the Command Line Tools. You can run them in two ways:

- **Native (Linux only):** The host CPU runs the program directly, without emulation. The binary  
  must contain a slice for the host's architecture:
  - An x86_64 PC runs the x86_64 slice.
  - An arm64 host, such as a board, a server or an Android phone with a Linux chroot, runs the  
    arm64 slice if its CPU has the [instructions that Apple uses](#which-slice-runs-where).
- **Unicorn:** Unicorn emulates the CPU. It runs any slice on Linux and macOS hosts, but is much  
  slower.

The Xcode and Command Line Tools license agreements govern where you may use the tools. Check the  
agreements before running the tools on other hardware.

## Which slice runs where

| Tools | Slices |
|---|---|
| Xcode 27.3 | arm64 |
| Command Line Tools 26.3 | x86_64 and arm64 |

Only the two versions in the table were tested. Xcode versions that still run on Intel Macs  
should have universal tools as well.

`emu-run-native` selects the slice that matches the host's architecture. With Unicorn, choose a  
slice with `--arch arm64` or `--arch x86_64`.

To run the arm64 slice natively, the CPU must support the instructions Apple uses, such as LSE  
atomics and RCpc loads. The Dimensity 9000 (Redmi K50 Pro) supports them. The RK3399 does not, so  
it can run the tools only under Unicorn.

## Setup

Follow the [README](README.md) to build the emulator. Include libc++ and zlib in the macOS runtime:

```sh
make loader helpers
make rt LIBCXX=1 ZLIB=1
TC=/path/to/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr
SDK=sdks/MacOSX27.3.sdk
```

For the Command Line Tools, set `TC` to `/path/to/CommandLineTools/usr` and link against the macOS  
26.5 SDK. The libtapi in the Command Line Tools cannot read the `.tbd` files in the 27.3 SDKs  
("unknown architecture arm64e.x1").

Keep the directory layout under `$TC` intact. `clang` needs `lib/clang/<version>`. `ld` loads  
`lib/libtapi.dylib`, `lib/libcodedirectory.dylib` and `lib/libLTO.dylib` relative to its own  
location.

Use `emu-run-native` to run the tools natively. `emu-run` uses Unicorn and stops the program after  
10 seconds. For real work, add `--timeout 0`.

## Compile and link

```sh
./emu-run-native "$TC/bin/clang" -target arm64-apple-macos14 -isysroot "$SDK" -c hello.c -o hello.o
./emu-run-native "$TC/bin/clang" -target arm64-apple-macos14 -isysroot "$SDK" hello.c -o hello
./emu-run-native "$TC/bin/clang++" -target arm64-apple-macos14 -isysroot "$SDK" -O2 hello.cpp -o hellopp
./emu-run-native "$TC/bin/ld" -arch arm64 -platform_version macos 14.0 27.3 \
  -syslibroot "$SDK" -lSystem hello.o -o hello
```

The two versions after `-platform_version` are the minimum version and the SDK version, in that  
order. If you omit `-c`, the driver calls `ld` for you. `-flto` and `-flto=thin` work.

`ld` signs arm64 macOS programs ad hoc, as it does on a Mac. For iOS and x86_64 macOS, `ld` signs  
programs only if you pass `-adhoc_codesign`. For an iOS device, sign the program with `codesign`  
afterwards.

For both arm64 and x86_64 targets, the object files and programs were byte-for-byte identical to  
those produced by the same tools on a Mac. Native mode and Unicorn also produced identical files.

## Speed

Compile times with `-O2 -c` for `arm64-apple-macos14`:

| Source | Native, x86_64 PC | Native, Dimensity 9000 | Unicorn, x86_64 PC | Host clang 23.1.6, x86_64 PC |
|---|---:|---:|---:|---:|
| `hello.c` | 0.07 s | 0.24 s | 0.9 s | 0.01 s |
| `templates.cpp` (208 lines) | 1.4 s | 3.4 s | 58 s | 1.0 s |
| SQLite amalgamation (`sqlite3.c`) | 12.5 s | 27 s | 446 s | 9.1 s |

In native mode, the PC ran the x86_64 slice from Command Line Tools 26.3. The phone and Unicorn  
both ran the arm64 `clang` from Xcode 27.3. The last column shows times for a `clang` built for  
Linux, using the same target and SDK.

Link times with `ld` from Xcode 27.3:

| Input | Native, Dimensity 9000 | Unicorn, x86_64 PC |
|---|---:|---:|
| Hello world | 0.3 s | 4 s |
| SQLite (1.4 MB of object files) | 0.3 s | 45 s |
| Dynamic library (320 object files) | 0.3 s | 16 s |

## Tested

On a Redmi K50 Pro (Dimensity 9000) running Arch Linux in a chroot on Android, Xcode 27.3's  
arm64 `clang` successfully built a native Linux toolchain using macho-emu's `--native` mode.  
The build used CMake and Ninja to compile LLVM 23.1.7, including Clang, LLD and clang-tools-extra.

Xcode's `clang` targeted Linux with `--target=aarch64-unknown-linux-gnu` and used the host's  
linker via `--ld-path=/usr/bin/ld`. The resulting Linux Clang runs without any issues.

This works because programs running under macho-emu have direct access to the host's file  
system and can launch native host programs. Xcode's `clang` can therefore use the host's  
headers and libraries, including glibc and libstdc++, and invoke the system linker just like  
a native Linux compiler.

The funny thing is: The Clang we built runs faster than the host’s own Clang.
