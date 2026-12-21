# The C++ loader

Run `make loader` from the directory containing `emu-run`. The loader uses C++14. It links  
Unicorn statically (own build) or loads the system library at the first use (see the README). The paths below are relative to [src/loader/](src/loader/).

## From the command line to the first instruction

1. `driver/options.cpp` parses the arguments up to the executable name. The remaining arguments  
   belong to the guest. `main.cpp` locates the runtime relative to the loader executable.
2. `Machine::run` in `core/machine.cpp` selects a slice, checks the CPU model and creates the  
   backend. A universal binary may contain several usable slices. Only infer another CPU model  
   if the user left it unspecified. `--arch` takes exactly the named slice (`readArchImage`).  
   Without it, the CPU model decides (`readImage`), and with `--native` the default model is  
   that of the host (`defaultCpu`), so that the host's slice runs.
3. `core/program.cpp` maps the executable and any dylibs. `core/stack.cpp` lays out the initial  
   stack. A dynamic executable starts in the runtime's startup code with the stack pointer and  
   address of `main` in the first two argument registers.
4. `core/execute.cpp` runs the CPU until the guest exits, hits a limit or faults. A backend reports  
   a CPU fault through `Fault`. The machine adds the register values before throwing `Fail`.  
   `main.cpp` prints the diagnostic and returns the exit code.

Check `core/arch.h` before using a register value as an address. On arm64_32, registers are  
64 bits wide but pointers and Mach-O headers use the 32-bit layout. The CPU still executes  
AArch64 instructions. `takeRestart` handles instruction fetches above 4 GB when the low 32 bits  
point to mapped code.

## Loading an image

`macho/macho.cpp` reads thin and universal files. `Bytes::slice` keeps the file mapping alive  
without copying it. Use `data()` for reads. `mutableData()` makes a private copy of a mapped view  
before returning a writable pointer. `LoadCommands` advances the cursor for both static and  
dynamic images.

For a missing dylib, follow `DynLoader::candidates` in `macho/loader.cpp`. For an unresolved  
symbol, follow the import from `macho/binding.cpp` through `DynLoader::lookup` to the exports in  
`macho/image.cpp`. Positive ordinals select a dependency by load order. Flat and weak lookups  
can search all images. The loader binds lazy imports at startup.

`DynLoader::candidates` also tries `<runtime directory>/<file name>` for a dylib below `/usr/lib` or  
`/System/Library`. `build.sh` puts `libresolv.9.dylib` there, and `libc++.1.dylib`, `libc++abi.dylib` and  
`libz.1.dylib` with `LIBCXX=1` and `ZLIB=1`. It also builds `libobjc.A.dylib` and, for the 64-bit architectures, `Foundation`,  
`CoreFoundation` and `CoreAnalytics`, the stand-ins that Xcode's ld imports (`usrlib/objc.c`,  
`foundation.c`, `coreanalytics.c`). When none is found, `loadDeps` names the directory and  
the build option. `LC_CODE_SIGNATURE` is ignored in every image. Xcode's clang is such a dynamic  
program (chained fixups, `LC_RPATH`, TLV descriptors).  

`macho/rebase.cpp` handles classic rebase opcodes. Chained fixups interleave rebases and binds,  
so both operations share a walk in `macho/binding.cpp`. Once addresses are final,  
`macho/runtime.cpp` publishes image, initializer, unwind and thread-local storage information.  
The runtime tables have 256 slots. The loader warns if it cannot publish every entry.

## CPU backends and memory

`cpu/cpu.h` names registers by role. For example, `R_NUM` identifies the system call number in  
x16, r12 or rax. Both backends implement `Memory` so the loader and system calls can access  
guest addresses without knowing which backend owns the mapping.

`mmap` and `munmap` (`syscalls/memory.cpp`) use a first-fit allocator over a range of addresses, which merges
free neighbours (`syscalls/ranges.h`). 64-bit guests get 64 GB to 252 GB (`HEAP64_BASE`, above the dylibs and
below the helper area of the native runner), 32-bit guests 0x20000000 to 0x60000000. Each block is followed
by an unmapped guard page. `munmap` unmaps the pages, which the native runner frees on the host. Everything that
must lie below 4 GB asks for it with `emu_map_low` (the stacks of the threads: the table `owner` of
`emu_tself` covers only the first 4 GB); in a 32-bit guest it is the same call as `mmap`.

- `cpu/unicorn/unicorn.cpp` maps host memory with `uc_mem_map_ptr`. A hook that catches a  
  `Fail` stops emulation and saves the exception for `run` to rethrow. ARM instruction decoding  
  for `--check-align` lives in `cpu/unicorn/alignment.cpp`. `cpu/unicorn/unicorn-api.cpp` holds the table  
  of the Unicorn functions that `unicorn.cpp` calls (`ucf->mem_map_ptr` and so on). It is filled  
  with `dlsym` the first time Unicorn is needed, or from the linked symbols in a static build.
- `cpu/native/native.cpp` exchanges registers and mapping requests with the Linux helper. Each  
  request contains four words. Map requests also pass a descriptor via `SCM_RIGHTS`. For a  
  private file mapping the protection occupies the low byte of the fourth word and the page  
  offset occupies the remaining bits. Three more requests save a thread's context into a helper  
  slot, load it from a slot and set the time slice. The helper saves what the register block lacks  
  (other registers, flags, FP and SIMD state) from the signal context. Its timer signal reports the  
  end of a slice like a system call, with the kind of the message after the registers. The loader's  
  `contextSave` and `contextRestore` copy the register block and name the slot.
- `cpu/native/memory.cpp` keeps writable pages in shared memfds. Read-only file pages can stay  
  privately mapped in both processes until the loader writes to them or grants write access.  
  `promote` then copies those pages to shared memory so both processes see the change.

## System calls and threads

`core/interrupt.cpp` distinguishes ARM supervisor calls from CPU exceptions. The x86_64  
`syscall` hook enters the same dispatcher in `syscalls/syscalls.cpp`. When adding a call, check  
`syscalls/abi.h` against the stubs in `src/macho-runtime/syscalls/`. File, process and virtual  
memory operations live in separate files. Check the return convention before translating  
an error. Some calls return a Darwin errno, others its negative or a Mach kernel result.

With `--trace`, the dispatcher sends each call through `syscalls/trace.cpp`, which writes one line
with the guest thread, the call name, its arguments and the result. It has its own table of the
return conventions, so a new call needs a row there. Without `--trace` the cost is one branch.

`core/scheduler.cpp` (Unicorn and `--native --green-threads`) saves and restores the contexts of the CPU backend. A thread in the runtime's  
`__emulibc` section can finish a non-reentrant operation before another thread runs. When no  
thread is runnable, the scheduler advances virtual time to the earliest deadline or reports  
deadlock if there is none.

`Syscalls::startProcess` in `syscalls/process.cpp` starts the programs of the guest. A Mach-O file runs  
through `emu-run` again (`isMachO`; on a macOS host only the program of the run), anything else through  
the host's `posix_spawn` or `execve`, with the guest's environment and file actions. Directory listing is  
`FileOp::ListDir` in `syscalls/files.cpp`: the loader reads the whole directory and the C library keeps  
the list in its `DIR` (`libc/file-extra.c`).  

Wait and wake are one pair of calls, `emu_fwait(address, value, microseconds)` and  
`emu_fwake(address, n)`, with the meaning of `futex(2)`: the scheduler blocks a thread only if the  
word still has the value, and `emu_texit(tid)` clears a word and wakes its waiters when the  
thread has ended. The C library builds its mutexes, condition variables, once controls and  
rwlocks on them with atomic operations. The running thread is found from the stack pointer  
(`emu_tself` in `libc/pthread-stubs.c`: the runtime allocates the thread stacks, aligned to  
64 KB, and keeps a table with the thread number for every 64 KB of them), not from a register or a  
global that the loader writes.

### Real threads (`--native` without `--green-threads`)

`NativeCpu` then starts the helper in a mode in which every guest thread is a thread of the  
helper process (`clone` with `CLONE_VM`, `CLONE_FILES`, `CLONE_SIGHAND` and `CLONE_THREAD`, in  
`spawn` in `native-runner/helper.c`). The seccomp filter is inherited. A thread has its own  
state in a 64 KB block of the helper (its signal stack, the registers of the message in progress,  
its channel), found from the stack pointer in the signal handler.

- Each thread has a socket pair to the loader (the loader's end is served by a thread of the  
  loader, `NativeCpu::serve`). The loader sends the child's end with `SCM_RIGHTS` in the  
  `Spawn` request (the registers of the new thread follow in `SpawnArgs`).
- One lock protects the loader state (`NativeCpu::lock`). A thread holds it while it handles  
  a call and while it sends the reply, and lets go while it waits for the helper and around  
  host calls that block (`Machine::HostWait`: read, write, wait4).
- Requests that change the mappings carry a sequence number, and the helper applies them in  
  that order, whichever thread receives them.
- `emu_fwait`, `emu_fwake`, `emu_tyield` and `emu_texit` never leave the helper: the SIGSYS handler  
  calls `futex` (the shared kind, because the kernel wakes the tid word of an ended thread that way)  
  and `sched_yield`. The thread that ends clears its tid word, tells the loader and exits.  
  A new thread starts with an empty signal mask, as it inherits the one of the handler.
- The program ends when a thread calls `exit` or `abort`, faults, the time limit passes, or the last  
  thread ends. The thread of the loader that notices it records the reason, kills the helper and  
  wakes the first one, which throws it from `runThreads`. `main.cpp` does not delete the machine, so that  
  threads of the loader that are still running do not use freed objects.
- No pinning to one CPU (`RunnerAffinity`) in this mode. The helper asks for `SIGKILL`  
  when the loader ends. `fork` fails with `ENOTSUP`, and `exec` ends the helper before it replaces  
  the loader.
- A deadlock cannot be detected: `--timeout` ends the run with 117.

The loader built with `-fsanitize=thread` (`make -C src/loader CXX=clang++ CXXFLAGS="-std=c++14  
-O1 -g -fsanitize=thread" OUT=...`) runs the thread tests of x86_64 without a report.

On ARM32 the low bit of `R_PC` selects Thumb mode. Write the PC before the CPSR because Unicorn  
resets Thumb state on a PC write. On ARM a context switch also clears the exclusive monitor.  
The scheduler runs a short CLREX stub so a store-exclusive cannot succeed using a reservation  
from before the switch. Native execution needs no stub: the return from the signal clears the  
monitor. On ARM32 the helper also keeps the Thumb bit in bit 0 of the PC it reports.
