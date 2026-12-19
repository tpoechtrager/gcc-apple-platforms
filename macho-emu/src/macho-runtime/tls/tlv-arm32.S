// __tlv_bootstrap is the initial thunk of every thread-local descriptor {thunk, key, offset}. The loader
// does not run dyld, so the thunk stays: it returns the address of the variable in r0 (emu_tls_get in
// tlv.c); the descriptor is in r0. It preserves r1 to r8, r10, r11, sp and the VFP registers, as the
// compiler relies on (Clang's CSR_iOS_TLSCall), and sets r9 and r12 to a poison value before it returns:
// the calling convention of the call allows dyld's tlv_get_addr to change them, so a compiler that
// keeps a value in either register over the call must fail here, not only on a device.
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
  mvn       r9, #0
  mvn       r12, #1
  bx        lr
