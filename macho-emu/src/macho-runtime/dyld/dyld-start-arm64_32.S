// Entry point of the C library image that stands in for libSystem when the loader runs a dyld-linked
// arm64_32 program (see dyld-start-arm64.S). The stack has 4 byte words: argc, argv, NULL, envp, NULL,
// apple strings. The loader starts here with x0 = the initial stack and x1 = main of the program.
  .text
  .p2align  2
  .globl    start_dyn
start_dyn:
  mov       x19, x0
  mov       x20, x1
  and       sp, x19, #~15
  mov       x0, x19
  bl        ___libc_init
  bl        _run_mod_init
  bl        _run_mod_init_dyn
  ldr       w0, [x19]
  add       x1, x19, #4
  add       x2, x1, x0, lsl #2
  add       x2, x2, #4
  mov       x3, #0
  blr       x20
  bl        _exit
  brk       #0
