// Entry point of the C library image that stands in for libSystem when the loader runs a dyld-linked
// arm64 program. The loader binds the imports of the program to the symbols of this image and
// starts here with x0 = the initial stack (argc, argv, envp, apple strings) and x1 = main of the
// program (run_mod_init runs the initializers of this image, then run_mod_init_dyn those of the program).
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
  ldr       x0, [x19]
  add       x1, x19, #8
  add       x2, x1, x0, lsl #3
  add       x2, x2, #8
  mov       x3, #0
  blr       x20
  bl        _exit
  brk       #0
