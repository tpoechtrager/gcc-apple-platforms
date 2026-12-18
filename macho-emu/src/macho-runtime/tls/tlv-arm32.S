// __tlv_bootstrap is the initial thunk of every thread-local descriptor {thunk, key, offset}. The loader
// does not run dyld, so the thunk stays: it returns the address of the variable in r0 (emu_tls_get in
// tlv.c); the descriptor is in r0. Like tlv_get_addr it preserves every register except r0 and the flags
// (the compiler relies on that), also the VFP registers.
  .syntax unified
  .text
  .p2align  2
  .code     32
  .globl    __tlv_bootstrap
__tlv_bootstrap:
  push      {r1-r12, lr}
#if __ARM_ARCH < 7
  vpush     {d0-d7}
  mov       r4, sp
  bic       sp, sp, #7
  bl        _emu_tls_get
  mov       sp, r4
  vpop      {d0-d7}
#else
  vpush     {d0-d7}
  vpush     {d16-d31}
  mov       r4, sp
  bic       sp, sp, #7
  bl        _emu_tls_get
  mov       sp, r4
  vpop      {d16-d31}
  vpop      {d0-d7}
#endif
  pop       {r1-r12, lr}
  bx        lr
