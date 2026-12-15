// Entry point of static x86_64 programs. The loader builds the stack like the kernel:
// [rsp] = argc, then argv, NULL, envp, NULL, apple strings. rsp is 16 byte aligned.
// crt1-raw.o (-DRAW_EXIT) calls _exit instead of exit() after main.
  .text
  .p2align  4
  .globl    start
start:
  movq      %rsp, %rbx
  andq      $-16, %rsp
  movq      %rbx, %rdi
  call      ___libc_init
  call      _run_mod_init
  movq      (%rbx), %rdi
  leaq      8(%rbx), %rsi
  leaq      16(%rbx,%rdi,8), %rdx
  xorl      %ecx, %ecx
  call      _main
  movl      %eax, %edi
#ifdef RAW_EXIT
  call      __exit
#else
  call      _exit
#endif
  ud2
