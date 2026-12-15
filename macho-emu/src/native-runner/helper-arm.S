@ Start code of helper32 (see helper.c). ARM state, no libc.
  .syntax   unified
  .arm
  .text
  .p2align  2
  .globl    _start
_start:
  bl        helper_main
  udf       #0

@ rt_sigreturn, the return address of the SIGSYS handler: it must lie inside the image (seccomp filter)
  .globl    emu_restorer
emu_restorer:
  mov       r7, #173
  svc       #0
  udf       #0

@ emu_jump(regs): r0, r1, sp and pc from the block of 16 words, the other registers are cleared.
  .globl    emu_jump
emu_jump:
  mov       r12, r0
  ldr       r2, [r12, #52]
  ldr       r3, [r12, #60]
  ldr       r0, [r12]
  ldr       r1, [r12, #4]
  mov       sp, r2
  mov       r2, #0
  mov       r4, #0
  mov       r5, #0
  mov       r6, #0
  mov       r7, #0
  mov       r8, #0
  mov       r9, #0
  mov       r10, #0
  mov       r11, #0
  mov       r12, #0
  mov       lr, #0
  bx        r3
