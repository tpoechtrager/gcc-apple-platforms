@ Entry point of static programs. The loader builds the stack like the kernel:
@ [sp] = argc, then argv, NULL, envp, NULL, apple strings.
@ crt1-raw.o (-DRAW_EXIT) calls _exit instead of exit() after main.
  .syntax   unified
  .arm
  .text
  .p2align  2
  .globl    start
start:
  mov       r4, sp
#ifdef __ARM_ARCH_7K__
  bic       sp, sp, #15		@ AAPCS16: 16 byte aligned stack
#else
  bic       sp, sp, #7
#endif
  mov       r0, r4
  bl        ___libc_init
  bl        _run_mod_init
  ldr       r0, [r4]
  add       r1, r4, #4
  add       r2, r1, r0, lsl #2
  add       r2, r2, #4
  mov       r3, #0
  bl        _main
#ifdef RAW_EXIT
  bl        __exit
#else
  bl        _exit
#endif
  udf       #0
