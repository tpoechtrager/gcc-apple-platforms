// Test the wrapper functions of C++ thread_local variables with the
// thread-local variables of Darwin.  As in Clang's code, every variable with
// external linkage that this file defines has a wrapper _ZTW<name>, also
// without dynamic initialization, and the variable itself is not exported.
// A variable that this file only declares is accessed through the wrapper,
// and the destructors are registered with _tlv_atexit.
// { dg-do compile { target { aarch64-*-darwin* && lp64 } } }
// { dg-options "-O0 -mios-version-min=15.0" }

struct S { S (); ~S (); int x; };
thread_local int i = 5;
extern thread_local int e;
extern thread_local S es;
thread_local S s;
static thread_local int si = 7;
static thread_local S ss;

int
f ()
{
  return i + e + es.x + s.x + si + ss.x;
}

// The wrappers.
// { dg-final { scan-assembler {\.globl __ZTW1i\n} } }
// { dg-final { scan-assembler {\.globl __ZTW1s\n} } }
// { dg-final { scan-assembler {\n__ZTWL2ss:\n} } }
// { dg-final { scan-assembler-not {\.globl __ZTW1e\n} } }
// { dg-final { scan-assembler-not {\n__ZTW1e:\n} } }
// The variables are not exported.
// { dg-final { scan-assembler-not {\.globl _i\n} } }
// { dg-final { scan-assembler-not {\.globl _s\n} } }
// { dg-final { scan-assembler {\n_i:\n\t\.quad\t__tlv_bootstrap\n} } }
// Accesses of a declared variable call the wrapper, those of a variable
// with dynamic initialization too, and those of one without it do not.
// { dg-final { scan-assembler {bl\t__ZTW1e\n} } }
// { dg-final { scan-assembler {bl\t__ZTW2es\n} } }
// { dg-final { scan-assembler {bl\t__ZTW1s\n} } }
// { dg-final { scan-assembler {bl\t__ZTWL2ss\n} } }
// { dg-final { scan-assembler {adrp\tx0, _i@TLVPPAGE\n} } }
// { dg-final { scan-assembler-not {bl\t__ZTW1i\n} } }
// { dg-final { scan-assembler {adrp\tx0, __ZL2si@TLVPPAGE\n} } }
// The wrapper of a variable with dynamic initialization runs the init
// function, which is local, and the destructors use _tlv_atexit.
// { dg-final { scan-assembler {bl\t___tls_init\n} } }
// { dg-final { scan-assembler-not {\.globl ___tls_init\n} } }
// { dg-final { scan-assembler-not {\.globl __ZTH} } }
// { dg-final { scan-assembler {bl\t__tlv_atexit\n} } }
// { dg-final { scan-assembler-not {__cxa_thread_atexit} } }
