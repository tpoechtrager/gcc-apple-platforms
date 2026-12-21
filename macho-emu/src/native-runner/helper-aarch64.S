// Start code of helper64 (see helper.c). No libc.
  .text
  .p2align  2
  .globl    _start
_start:
  bl        helper_main
  brk       #0

// rt_sigreturn, the return address of the SIGSYS handler: it must lie inside the image (seccomp filter)
  .globl    emu_restorer
emu_restorer:
  mov       x8, #139
  svc       #0
  brk       #0

// emu_jump(regs): x0, x1, sp and pc from the block (x0-x30, sp, pc), the other registers are cleared.
  .globl    emu_jump
emu_jump:
  mov       x16, x0
  ldr       x2, [x16, #248]
  ldr       x17, [x16, #256]
  ldp       x0, x1, [x16]
  mov       sp, x2
  mov       x2, xzr
  mov       x3, xzr
  mov       x4, xzr
  mov       x5, xzr
  mov       x6, xzr
  mov       x7, xzr
  mov       x8, xzr
  mov       x9, xzr
  mov       x10, xzr
  mov       x11, xzr
  mov       x12, xzr
  mov       x13, xzr
  mov       x14, xzr
  mov       x15, xzr
  mov       x16, xzr
  mov       x18, xzr
  mov       x19, xzr
  mov       x20, xzr
  mov       x21, xzr
  mov       x22, xzr
  mov       x23, xzr
  mov       x24, xzr
  mov       x25, xzr
  mov       x26, xzr
  mov       x27, xzr
  mov       x28, xzr
  mov       x29, xzr
  mov       x30, xzr
  br        x17

// long emu_clone(flags, stack, ctid, fn, arg): clone(2) with CLONE_CHILD_CLEARTID at ctid. The child runs fn(arg)
// on the new stack and never returns; the parent gets the result of the system call.
  .globl    emu_clone
emu_clone:
  and       x1, x1, #-16
  stp       x3, x4, [x1, #-16]!
  mov       x4, x2
  mov       x2, xzr
  mov       x3, xzr
  mov       x8, #220
  svc       #0
  cbnz      x0, 1f
  ldp       x1, x0, [sp], #16
  mov       x29, xzr
  blr       x1
  brk       #0
1:
  ret
