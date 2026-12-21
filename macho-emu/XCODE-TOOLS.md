# Xcode's clang

macho-emu runs the `clang` of Xcode. You can run it in two ways:

- **Native (Linux only):** The host CPU runs the program directly, without emulation. The binary  
  must contain a slice for the host's architecture:
  - An x86_64 PC runs the x86_64 slice.
  - An arm64 host, such as a board, a server or an Android phone with a Linux chroot, runs the  
    arm64 slice if its CPU has the [instructions that Apple uses](#which-slice-runs-where).
- **Unicorn:** Unicorn emulates the CPU. It runs any slice on Linux and macOS hosts, but is much  
  slower.

The Xcode license agreement governs where you may use the tools. Check the agreement before  
running them on other hardware.

## Which slice runs where

| Tools | Slices |
|---|---|
| Xcode 27.3 | arm64 |

Only Xcode 27.3 was tested. Xcode versions that still run on Intel Macs  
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

Keep the directory layout under `$TC` intact. `clang` needs `lib/clang/<version>`.

Use `emu-run-native` to run clang natively. `emu-run` uses Unicorn and stops the program after  
10 seconds. For real work, add `--timeout 0`.

## Compile

```sh
./emu-run-native "$TC/bin/clang" -target arm64-apple-macos14 -isysroot "$SDK" -c hello.c -o hello.o
./emu-run-native "$TC/bin/clang++" -target arm64-apple-macos14 -isysroot "$SDK" -O2 -c hello.cpp -o hellopp.o
```

Native mode and Unicorn produce identical object files.
