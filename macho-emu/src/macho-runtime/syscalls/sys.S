@ System call stubs. The loader implements the numbers of Darwin where they
@ exist (exit 1, read 3, write 4, mmap 197), 0x1000 for abort and 0x1001 to 0x1003 for the
@ vm functions of Mach (see macho-runtime/libc/mach.c).
  .syntax   unified
  .arm
@ In the section of the C library: the scheduler must not switch threads inside a stub (see
@ include/emulibc.h).
  .section  __TEXT,__emulibc,regular,pure_instructions
  .p2align  2
  .macro    SYS name, num
  .globl    \name
\name:
  mov       r12, #\num
  svc       #0x80
  bx        lr
  .endm
  .macro    SYSL name, num
  .globl    \name
\name:
  ldr       r12, =\num
  svc       #0x80
  bx        lr
  .ltorg
  .endm
  SYS       ___armv7run_exit, 1
  SYS       _read, 3
  SYS       _write, 4
  SYS       ___armv7run_open, 5
  SYSL      _emu_open, 0x1006
  SYSL      _emu_spawn, 0x1007
  SYSL      _emu_wait, 0x1008
  SYSL      _emu_fork, 0x1009
  SYSL      _emu_execve, 0x100a
  SYSL      _emu_dup2, 0x100d
  SYSL      _arc4random, 0x100e
  SYSL      _emu_pipe, 0x100f
  SYSL      _emu_tnew, 0x1010
  SYSL      _emu_fwait_raw, 0x1011
  SYSL      _emu_fwake_raw, 0x1012
  SYSL      _emu_tyield, 0x1013
  SYSL      _emu_texit, 0x1014
  SYSL      _emu_map_low, 0x1015
  SYSL      _emu_clock, 0x1016
  SYSL      _emu_host_info, 0x1017
  SYSL      _emu_terminal_info, 0x1018
  SYSL      _emu_munmap, 73
  SYSL      _emu_madvise, 75
  SYS       _close, 6
  SYS       _unlink, 10
  SYS       _getpid, 20
  SYS       _getppid, 39
@ Normalize Darwin's ARM and watchOS calling conventions for the loader.
  .globl    _lseek
_lseek:
#ifdef __ARM_ARCH_7K__
  ldr       r1, [sp]
#else
  mov       r12, r3
  mov       r3, r2
  mov       r2, r1
  mov       r1, r12
#endif
  mov       r12, #199
  svc       #0x80
  bx        lr
  SYS       _emu_map, 197
  SYSL      _emu_info, 0x1004
  SYSL      _emu_file_extra, 0x1005
  SYS       ___armv7run_abort, 0x1000
  SYSL      ___armv7run_vm_allocate, 0x1001
  SYSL      ___armv7run_vm_deallocate, 0x1002
  SYSL      ___armv7run_vm_remap, 0x1003

@ int setjmp(jmp_buf): r4-r11, sp, lr, d8-d15. Offsets in words: regs 0-9, d8-d15 at 10.
  .globl    _setjmp, __setjmp, _sigsetjmp
_setjmp:
__setjmp:
_sigsetjmp:
  stmia     r0!, {r4-r11}
  str       sp, [r0], #4
  str       lr, [r0], #4
  vstmia    r0, {d8-d15}
  mov       r0, #0
  bx        lr

  .globl    _longjmp, __longjmp, _siglongjmp
_longjmp:
__longjmp:
_siglongjmp:
  ldmia     r0!, {r4-r11}
  ldr       sp, [r0], #4
  ldr       lr, [r0], #4
  vldmia    r0, {d8-d15}
  movs      r0, r1
  moveq     r0, #1
  bx        lr
