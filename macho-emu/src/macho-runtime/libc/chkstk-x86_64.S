// ____chkstk_darwin (four underscores: what Apple's Clang calls on x86_64; ___chkstk_darwin with three is the same
// function): the stack probe that Clang calls for a frame or an alloca of more than a page. The size is in
// rax, and the caller subtracts it from rsp after the call. The function reads one word in every page between the
// stack pointer of the caller and that address minus the size, so that the kernel grows the stack (or the guard page
// faults) in order. It preserves every register (rax too) except the flags.
  .text
  .p2align  4
  .globl    ____chkstk_darwin
  .globl    ___chkstk_darwin
____chkstk_darwin:
___chkstk_darwin:
  pushq     %rcx
  pushq     %r11
  leaq      24(%rsp), %rcx
  movq      %rax, %r11
1:
  cmpq      $0x1000, %r11
  jbe       2f
  subq      $0x1000, %rcx
  testq     %rcx, (%rcx)
  subq      $0x1000, %r11
  jmp       1b
2:
  subq      %r11, %rcx
  testq     %rcx, (%rcx)
  popq      %r11
  popq      %rcx
  retq
