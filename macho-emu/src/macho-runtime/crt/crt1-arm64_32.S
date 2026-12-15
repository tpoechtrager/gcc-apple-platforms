// Entry point of static arm64_32 programs (AArch64 code, 32-bit pointers). The loader builds the
// stack like the kernel: [sp] = argc, then argv, NULL, envp, NULL, apple strings, all 4 byte words.
// sp is 16 byte aligned. crt1-raw.o (-DRAW_EXIT) calls _exit instead of exit() after main.
  .text
  .p2align  2
  .globl    start
start:
  mov       x19, sp
  and       sp, x19, #~15
  mov       x0, x19
  bl        ___libc_init
  bl        _run_mod_init
  ldr       w0, [x19]
  add       x1, x19, #4
  add       x2, x1, x0, lsl #2
  add       x2, x2, #4
  mov       x3, #0
  bl        _main
#ifdef RAW_EXIT
  bl        __exit
#else
  bl        _exit
#endif
  brk       #0
