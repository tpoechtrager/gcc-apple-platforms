// __tlv_bootstrap is the initial thunk of every thread-local descriptor {thunk, key, offset}. The loader
// does not run dyld, so the thunk stays: it returns the address of the variable (emu_tls_get in
// tlv.c). Like tlv_get_addr it preserves every register except x0 (the compiler relies on that).
  .text
  .p2align  2
  .globl    __tlv_bootstrap
__tlv_bootstrap:
  stp       x29, x30, [sp, #-16]!
  stp       x1, x2, [sp, #-16]!
  stp       x3, x4, [sp, #-16]!
  stp       x5, x6, [sp, #-16]!
  stp       x7, x8, [sp, #-16]!
  stp       x9, x10, [sp, #-16]!
  stp       x11, x12, [sp, #-16]!
  stp       x13, x14, [sp, #-16]!
  stp       x15, x16, [sp, #-16]!
  str       x17, [sp, #-16]!
  stp       q0, q1, [sp, #-32]!
  stp       q2, q3, [sp, #-32]!
  stp       q4, q5, [sp, #-32]!
  stp       q6, q7, [sp, #-32]!
  bl        _emu_tls_get
  ldp       q6, q7, [sp], #32
  ldp       q4, q5, [sp], #32
  ldp       q2, q3, [sp], #32
  ldp       q0, q1, [sp], #32
  ldr       x17, [sp], #16
  ldp       x15, x16, [sp], #16
  ldp       x13, x14, [sp], #16
  ldp       x11, x12, [sp], #16
  ldp       x9, x10, [sp], #16
  ldp       x7, x8, [sp], #16
  ldp       x5, x6, [sp], #16
  ldp       x3, x4, [sp], #16
  ldp       x1, x2, [sp], #16
  ldp       x29, x30, [sp], #16
  ret
