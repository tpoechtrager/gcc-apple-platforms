# The C++ loader

Run `make loader` from the directory containing `emu-run`. The loader uses C++14 and links  
Unicorn statically. The paths below are relative to [src/loader/](../src/loader/).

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

`DynLoader::candidates` also tries `<runtime directory>/<file name>` for a dylib below `/usr/lib`.  
`build.sh` puts `libresolv.9.dylib` there, and `libc++.1.dylib`, `libc++abi.dylib` and  
`libz.1.dylib` with `LIBCXX=1` and `ZLIB=1`. When none is found, `loadDeps` names the directory and  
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

- `cpu/unicorn/unicorn.cpp` maps host memory with `uc_mem_map_ptr`. A hook that catches a  
  `Fail` stops emulation and saves the exception for `run` to rethrow. ARM instruction decoding  
  for `--check-align` lives in `cpu/unicorn/alignment.cpp`.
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

`core/scheduler.cpp` saves and restores the contexts of the CPU backend. A thread in the runtime's  
`__emulibc` section can finish a non-reentrant operation before another thread runs. When no  
thread is runnable, the scheduler advances virtual time to the earliest deadline or reports  
deadlock if there is none.

`Syscalls::startProcess` in `syscalls/process.cpp` starts the programs of the guest. A Mach-O file runs  
through `emu-run` again (`isMachO`; on a macOS host only the program of the run), anything else through  
the host's `posix_spawn` or `execve`, with the guest's environment and file actions. Directory listing is  
`FileOp::ListDir` in `syscalls/files.cpp`: the loader reads the whole directory and the C library keeps  
the list in its `DIR` (`libc/file-extra.c`).  

On ARM32 the low bit of `R_PC` selects Thumb mode. Write the PC before the CPSR because Unicorn  
resets Thumb state on a PC write. On ARM a context switch also clears the exclusive monitor.  
The scheduler runs a short CLREX stub so a store-exclusive cannot succeed using a reservation  
from before the switch. Native execution needs no stub: the return from the signal clears the  
monitor. On ARM32 the helper also keeps the Thumb bit in bit 0 of the PC it reports.
