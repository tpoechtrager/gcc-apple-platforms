@ Entry point of the C library image that stands in for libSystem when the loader runs a dyld-linked
@ 32-bit ARM program. The loader binds the imports of the program to the symbols of this image and
@ starts here with r0 = the initial stack (argc, argv, envp, apple strings) and r1 = main of the program
@ (bit 0 set for Thumb).
  .syntax   unified
  .arm
  .text
  .p2align  2
  .globl    start_dyn
start_dyn:
  mov       r4, r0
  mov       r5, r1
  bic       sp, r0, #15
  mov       r0, r4
  bl        ___libc_init
  bl        _run_mod_init_dyn
  ldr       r0, [r4]
  add       r1, r4, #4
  add       r2, r1, r0, lsl #2
  add       r2, r2, #4
  mov       r3, #0
  blx       r5
  bl        _exit
  udf       #0
