// System call stubs for arm64. The number goes into x16, svc #0x80 traps to the loader (the
// numbers are those of macho-runtime/syscalls/sys.S), the result is in x0. The loader implements exit 1, read 3, write
// 4, mmap 197, 0x1000 for abort and 0x1001 to 0x1003 for the vm functions of Mach (see macho-runtime/libc/mach.c).
// In the section of the C library: the scheduler must not switch threads inside a stub (see include/emulibc.h).
  .section  __TEXT,__emulibc,regular,pure_instructions
  .p2align  2
  .macro    SYS name, num
  .globl    \name
\name:
  mov       x16, #\num
  svc       #0x80
  ret
  .endm
  .macro    SYSW name, num
  SYS       \name, \num
  .endm
  SYS       ___armv7run_exit, 1
  SYS       _read, 3
  SYS       _write, 4
  SYS       _emu_map, 197
  SYS       _emu_info, 0x1004
  SYS       _emu_file_extra, 0x1005
  SYS       ___armv7run_abort, 0x1000
  SYS       ___armv7run_vm_allocate, 0x1001
  SYS       ___armv7run_vm_deallocate, 0x1002
  SYS       ___armv7run_vm_remap, 0x1003
  SYS       ___armv7run_open, 5
  SYS       _close, 6
  SYS       _unlink, 10
  SYS       _getpid, 20
  SYS       _getppid, 39
  SYSW      _lseek, 199

  SYS       _emu_open, 0x1006
  SYS       _emu_spawn, 0x1007
  SYS       _emu_wait, 0x1008
  SYS       _emu_fork, 0x1009
  SYS       _emu_execve, 0x100a
  SYS       _emu_dup2, 0x100d
  SYS       _arc4random, 0x100e
  SYS       _emu_pipe, 0x100f
  SYS       _emu_tnew, 0x1010
  SYS       _emu_fwait_raw, 0x1011
  SYS       _emu_fwake_raw, 0x1012
  SYS       _emu_tyield, 0x1013
  SYS       _emu_texit, 0x1014
  SYS       _emu_map_low, 0x1015
  SYS       _emu_clock, 0x1016
  SYS       _emu_host_info, 0x1017
  SYS       _emu_terminal_info, 0x1018
  SYS       _emu_munmap, 73
  SYS       _emu_madvise, 75

// int setjmp(jmp_buf): x19-x28, fp, lr, sp, d8-d15 (168 bytes of the 192 of jmp_buf).
  .globl    _setjmp, __setjmp, _sigsetjmp
_setjmp:
__setjmp:
_sigsetjmp:
  stp       x19, x20, [x0], #16
  stp       x21, x22, [x0], #16
  stp       x23, x24, [x0], #16
  stp       x25, x26, [x0], #16
  stp       x27, x28, [x0], #16
  stp       x29, x30, [x0], #16
  mov       x3, sp
  str       x3, [x0], #8
  stp       d8, d9, [x0], #16
  stp       d10, d11, [x0], #16
  stp       d12, d13, [x0], #16
  stp       d14, d15, [x0]
  mov       w0, #0
  ret

  .globl    _longjmp, __longjmp, _siglongjmp
_longjmp:
__longjmp:
_siglongjmp:
  mov       w2, w1
  ldp       x19, x20, [x0], #16
  ldp       x21, x22, [x0], #16
  ldp       x23, x24, [x0], #16
  ldp       x25, x26, [x0], #16
  ldp       x27, x28, [x0], #16
  ldp       x29, x30, [x0], #16
  ldr       x3, [x0], #8
  mov       sp, x3
  ldp       d8, d9, [x0], #16
  ldp       d10, d11, [x0], #16
  ldp       d12, d13, [x0], #16
  ldp       d14, d15, [x0]
  cmp       w2, #0
  csinc     w0, w2, wzr, ne
  ret

// ___chkstk_darwin: the prologue of a function with a large frame calls it with the size of the frame in x9. It
// touches the stack down to sp - x9, one page at a time, so that a stack overflow faults at the guard page
// and not somewhere beyond. x9 is kept; x16 and x17 are scratch registers.
  .globl    ___chkstk_darwin
___chkstk_darwin:
  mov       x17, sp
  mov       x16, x9
1:
  cmp       x16, #0x1000
  b.ls      2f
  sub       x17, x17, #0x1000
  ldr       xzr, [x17]
  sub       x16, x16, #0x1000
  b         1b
2:
  sub       x17, x17, x16
  ldr       xzr, [x17]
  ret
