// System call stubs for x86_64. The number goes into eax, the arguments are in rdi, rsi, rdx, r10, r8, r9
// (the fourth one moves from rcx to r10, as on Darwin), `syscall` traps to the loader (the numbers are those
// of macho-runtime/syscalls/sys.S), the result is in rax. A negative result is an error, as for the other architectures: no carry flag.
// The loader implements exit 1, read 3, write 4, mmap 197, 0x1000 for abort and 0x1001 to 0x1003 for the vm
// functions of Mach (see macho-runtime/libc/mach.c).
// In the section of the C library: the scheduler must not switch threads inside a stub (see include/emulibc.h).
  .section  __TEXT,__emulibc,regular,pure_instructions
  .p2align  4
  .macro    SYS name, num
  .globl    \name
\name:
  movl      $\num, %eax
  movq      %rcx, %r10
  syscall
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

// int setjmp(jmp_buf): rbx, rbp, r12-r15, rsp and the return address (64 bytes of the 148 of jmp_buf).
  .globl    _setjmp, __setjmp, _sigsetjmp
_setjmp:
__setjmp:
_sigsetjmp:
  movq      %rbx, 0(%rdi)
  movq      %rbp, 8(%rdi)
  movq      %r12, 16(%rdi)
  movq      %r13, 24(%rdi)
  movq      %r14, 32(%rdi)
  movq      %r15, 40(%rdi)
  leaq      8(%rsp), %rax
  movq      %rax, 48(%rdi)
  movq      (%rsp), %rax
  movq      %rax, 56(%rdi)
  xorl      %eax, %eax
  ret

  .globl    _longjmp, __longjmp, _siglongjmp
_longjmp:
__longjmp:
_siglongjmp:
  movl      %esi, %eax
  testl     %eax, %eax
  jnz       1f
  movl      $1, %eax
1:	movq	0(%rdi), %rbx
  movq      8(%rdi), %rbp
  movq      16(%rdi), %r12
  movq      24(%rdi), %r13
  movq      32(%rdi), %r14
  movq      40(%rdi), %r15
  movq      48(%rdi), %rsp
  jmpq      *56(%rdi)
