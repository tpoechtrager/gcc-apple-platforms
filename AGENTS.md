# AGENTS.md

Rules for AI agents that work on this fork. Read this before you change code
or write a commit.

## What this is

A port of GCC 16 to iOS, tvOS, watchOS, visionOS and Mac Catalyst, including
32-bit ARM (armv6, armv7, armv7s, armv7k) and arm64_32. It is based on the
[`gcc-16-branch` of iains](https://github.com/iains/gcc-16-branch) and is built
as a cross compiler.

The code of the port was written by an LLM. GCC does not accept such code.

## Never

- Never send a patch, bug report or comment to GCC, its mailing lists, its
  Bugzilla or iains' repositories. This includes reworked versions of the
  patches.
- Never push. The maintainer does that.
- Never copy code from Apple's GCC 4.2.
- Never add files from an Apple SDK, such as headers or `.tbd` files.
- Never add a copyright line for the Free Software Foundation or the GNU
  Toolchain Authors to a new file. See "Copyright".
- Never change, skip or xfail a test to make it pass.

## Copyright

- A new file has the GPL text, and the GCC Runtime Library Exception if it is
  part of a runtime library, but no copyright line.
- A file that is derived from an existing one keeps the notice of that file and
  names it:

  ```
  Copyright The GNU Toolchain Authors.
  Based on aarch64/darwin.h, contributed by Iain Sandoe.
  ```

- Do not remove or change the notices of existing files.

## Code

- Follow the GNU coding style. `contrib/check_GNU_style.sh` must be clean.
- Clang is the reference for the ABI: objects of both compilers must work in
  one program. Measure what Clang does before you read its sources. A known
  difference needs a reason.
- The options have the names and the meaning that they have in Clang.
- macOS, and ARM on ELF, must not change. Guard code of the port with
  `TARGET_MACHO`, `DARWIN_ARM` or `TARGET_AAPCS16`, or use a target hook.
- Keep changes outside `gcc/config` and `libgcc/config` small. Ask before you
  make a new one.
- Describe the platforms in `gcc/config/darwin-platforms.def`, not in new
  conditions in the code.
- Comments say why, not what. Write plain English without em dashes.
- If a change works and you cannot say why, stop and ask.

| Path | Purpose |
|---|---|
| `gcc/config/darwin-platforms.def` | Table of the platforms besides macOS |
| `gcc/config/darwin*` | Options, driver and version handling of all platforms |
| `gcc/config/arm/darwin.h`, `darwin.md` | 32-bit ARM on Mach-O |
| `gcc/config/arm/arm.cc` | ABI and PIC of 32-bit ARM, under `TARGET_MACHO` |
| `gcc/config/aarch64/darwin.h` | arm64 and arm64_32 on Mach-O |
| `gcc/config/aarch64/aarch64.cc` | C++ ABI of Clang (constructors, array cookie), under `TARGET_MACHO` |
| `gcc/config/aarch64/aarch64-builtins.cc` | Mangling of the Advanced SIMD types like Clang |
| `libgcc/config/arm/t-darwin` | libgcc of 32-bit ARM |
| `libgcc/config/darwin-tramp-table.h` | Pointers to nested functions without code made at run time |
| `gcc/testsuite/gcc.target/arm/darwin` | Tests for 32-bit ARM, in C |
| `gcc/testsuite/g++.target/arm/darwin` | Tests for 32-bit ARM, in C++ |
| `gcc/testsuite/gcc.target/aarch64/darwin` | Tests for arm64 and arm64_32, in C |
| `gcc/testsuite/g++.target/aarch64/darwin` | Tests for arm64 and arm64_32, in C++ |
| `macho-emu/` | Emulator that runs the test programs on Linux |

## 32-bit ARM

| | armv6 | armv7, armv7s | armv7k |
|---|---|---|---|
| Target | `armv6-apple-darwin` | `armv7-apple-darwin`, `armv7s-apple-darwin` | `armv7k-apple-darwin` |
| ABI | APCS, soft-float calls | APCS, soft-float calls | `-mabi=aapcs16`, hard float |
| Default mode | ARM | Thumb-2 | Thumb-2 |
| Exceptions | SjLj | SjLj | DWARF |
| Oldest system | iOS 4.2 | iOS 6.0 | watchOS 2.0 |

- armv6 has no `movw`/`movt` and no Thumb-2, and iOS 4.2 does not support
  `@rpath`.
- iOS does not run code that is made at run time.
- Symbol aliases and `-pg` are errors.

## arm64 and arm64_32

- arm64_32 (target `arm64_32-apple-darwin`) is the ILP32 ABI of AArch64 in a
  32-bit Mach-O file, for watchOS. The driver uses `-mabi=ilp32` and rejects
  `-mabi=lp64`. The default CPU is `apple-s4`, and `apple-s6` from
  `-mwatchos-version-min=26.0` on, as with Clang.
- arm64 and arm64_32 use DWARF exceptions. `__thread` uses emulated TLS.
- On every Apple arm64 target, constructors and destructors return `this`,
  `new[]` uses the ARM array cookie, and the Advanced SIMD types are mangled
  like structs (`__simd64_int8_t`), as Clang does. These changes broke the ABI
  against older objects of the port.

## Targets and options

- Besides `*-apple-darwin<N>`, configure accepts the target names of Clang,
  such as `arm64-apple-ios`, `arm64-apple-tvos-simulator` or
  `x86_64-apple-ios-simulator`.
- `-mtargetos=` and the `-m<os>-version-min=` options select the platform.
  `gcc/config/darwin-platforms.def` lists them.
- `-mcompact-unwind` is off by default: the driver passes `-no_compact_unwind`
  to ld64, as upstream GCC does (PR41260). Do not change the default.

## Tests

- Write the test first and see it fail. The test and the fix go into the same
  commit.
- Compare the results before and after the change. Nothing may get worse.
- A change of shared ARM code needs a test with `arm-linux-gnueabihf`, a change
  of shared Darwin code one with `aarch64-apple-darwin`.
- Compile tests need only the cross compiler, link tests also ld64 and an SDK,
  run tests a board that can run the program: `macho-emu`, a device or a
  simulator. `macho-emu/README.md` describes the board `macho-emu`.
- In the 32-bit ARM directories, `emu-*` tests run a program and need a board
  whose name contains `emu`. `link-*` tests need an SDK and are skipped on such
  a board.
- The emulator covers the generated code, not the dynamic linker and the system
  libraries. Write "in the emulator", not "on iOS".

## Commits

- The subject follows the existing commits: `arm, Darwin: Add ...`, with a
  period at the end.
- The second paragraph of every commit is this line, before the explanation:

  ```
  [This patch was generated by an LLM and is not meant for upstream GCC.]
  ```

- Then come the cause, the change and its limits, a `Testing:` section, and the
  ChangeLog entries. `contrib/gcc-changelog/git_check_commit.py` must be clean.
  Do not edit the `ChangeLog` files.
- `Testing:` lists only what was really run, and says what was not, such as
  "Nothing was run on an Apple system."
- No `Co-Authored-By` or `Signed-off-by` lines.
- Small commits. Each one builds and passes the tests.
- Stage files by name, never with `git add -A` or `git commit -a`.
- Keep the history linear: rebase, do not merge. A rebase keeps the author date
  and the committer date.
- Merge nothing from upstream GCC or iains' branch unless asked to.
