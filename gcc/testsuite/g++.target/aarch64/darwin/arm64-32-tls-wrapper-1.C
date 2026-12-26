// Test the C++ thread_local wrappers of arm64_32: the same functions and
// symbols as for arm64, with 32-bit addresses.
// { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O0 -mabi=ilp32 -mwatchos-version-min=9.0" }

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
// { dg-final { scan-assembler {adrp\tx0, _i@TLVPPAGE\n\tldr\tw0, \[x0, _i@TLVPPAGEOFF\]\n} } }
// { dg-final { scan-assembler {bl\t__tlv_atexit\n} } }
// { dg-final { scan-assembler {\n___tls_guard:\n\t\.long\t__tlv_bootstrap\n} } }
