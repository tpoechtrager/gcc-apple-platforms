// Entry point of the C library image that stands in for libSystem when the loader runs a dyld-linked
// x86_64 program. The loader binds the imports of the program to the symbols of this image and
// starts here with rdi = the initial stack (argc, argv, envp, apple strings) and rsi = main of the
// program (run_mod_init runs the initializers of this image, then run_mod_init_dyn those of the program).
  .text
  .p2align  4
  .globl    start_dyn
start_dyn:
  movq      %rdi, %rbx
  movq      %rsi, %r12
  andq      $-16, %rdi
  movq      %rdi, %rsp
  movq      %rbx, %rdi
  call      ___libc_init
  call      _run_mod_init
  call      _run_mod_init_dyn
  movq      (%rbx), %rdi
  leaq      8(%rbx), %rsi
  leaq      16(%rbx,%rdi,8), %rdx
  xorl      %ecx, %ecx
  call      *%r12
  movl      %eax, %edi
  call      _exit
  ud2
