# macho-emu: build the C++ loader, the helpers of --native and the runtimes.
#   make           all three; a runtime only for the architectures and platforms whose SDK is in sdks/
#   make loader    build/loader/emu-run (the first build fetches and builds Unicorn into tmp/), with the
#                  symlinks emu-run, emu-run-native (= emu-run --native) and emu-binfmt (the interpreter of
#                  tools/binfmt.sh) next to this Makefile
#   make helpers   build/native-runner/helper32, helper64 and helper-x86_64
#   make rt        build/macho-runtime/*, built again when a file of src/macho-runtime/ or env.sh changed
#   make rt-all    every runtime again
#   make check     self tests: arm64, armv7 and x86_64 in Unicorn (skipped without an SDK), then
#                  native: x86_64 on an x86_64 Linux host, arm64 and armv7 on an aarch64 Linux host
#                  (armv7 needs a CPU with AArch32). macOS: Unicorn only; helpers and rt are skipped there
#   make clean     removes build/ and the symlinks; Unicorn, ld64 and compiler-rt in tmp/ stay
# CXX selects the compiler of the loader (make CXX=clang++). V=1 shows the commands of the runtime build
# (otherwise they go to tmp/<runtime>.log and tmp/cctools.log).

HOST_ARCH := $(shell uname -m)
HOST_OS := $(shell uname -s)

all: loader helpers rt

# Symlinks, not scripts: a shell in front of every run of a test program costs as much time as the run.
loader:
	$(MAKE) -C src/loader
	ln -sf build/loader/emu-run emu-run
	ln -sf build/loader/emu-run emu-run-native
	ln -sf build/loader/emu-run emu-binfmt

ifeq ($(HOST_OS),Darwin)
# The helpers belong to --native (Linux only); the runtimes are built on Linux and copied (see README).
helpers:
	@echo "make helpers: skipped on macOS (the native mode is Linux only)"

rt rt-all:
	@echo "make $@: skipped on macOS (build build/macho-runtime/ on Linux and copy it, see README)"
else
helpers:
	src/native-runner/build-helpers.sh

rt:
	V=$(V) src/macho-runtime/build-all.sh

rt-all:
	V=$(V) src/macho-runtime/build-all.sh -f
endif

# EMU_NATIVE is set for every run, so that one from the environment does not turn the Unicorn runs native.
check: loader
	EMU_NATIVE=0 EMU_ARCH=arm64 tests/selftest.sh
	EMU_NATIVE=0 EMU_ARCH=armv7 tests/selftest.sh
	EMU_NATIVE=0 EMU_ARCH=x86_64 tests/selftest.sh
	tests/binfmt-magic.sh
ifeq ($(HOST_ARCH)-$(HOST_OS),x86_64-Linux)
	EMU_NATIVE=1 EMU_ARCH=x86_64 tests/selftest.sh
endif
ifeq ($(HOST_ARCH)-$(HOST_OS),aarch64-Linux)
	EMU_NATIVE=1 EMU_ARCH=arm64 tests/selftest.sh
	EMU_NATIVE=1 EMU_ARCH=armv7 tests/selftest.sh
endif

clean:
	rm -rf build emu-run emu-run-native emu-binfmt

.PHONY: all loader helpers rt rt-all check clean
