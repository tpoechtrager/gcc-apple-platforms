// Test the C++ thread_local wrappers of armv7k, which has the thread-local
// variables of Darwin from watchOS 2 on: the wrapper functions of Clang, a
// call of the wrapper for a declared variable, and _tlv_atexit.
// { dg-do compile { target armv7k-*-darwin* } }
// { dg-options "-O0 -mwatchos-version-min=2.0" }

struct S { S (); ~S (); int x; };
thread_local int i = 5;
extern thread_local int e;
thread_local S s;

int
f ()
{
  return i + e + s.x;
}

// { dg-final { scan-assembler {\.globl __ZTW1i\n} } }
// { dg-final { scan-assembler {\.globl __ZTW1s\n} } }
// { dg-final { scan-assembler-not {\.globl _i\n} } }
// { dg-final { scan-assembler {bl\t__ZTW1e\n} } }
// { dg-final { scan-assembler {bl\t__tlv_atexit\n} } }
// { dg-final { scan-assembler {\n___tls_guard:\n\t\.long\t__tlv_bootstrap\n} } }
