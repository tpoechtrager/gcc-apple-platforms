// Test C++ thread_local variables with the thread-local variables of Darwin:
// the dynamic initialization and the destructor run through the guard
// variable, which is a thread-local variable too, and _tlv_atexit, as Clang
// does.
// { dg-do compile { target { aarch64-*-darwin* && lp64 } } }
// { dg-options "-O2 -mios-version-min=15.0" }

struct S { int v; S (); ~S (); };
int init ();
thread_local int dyn = init ();
thread_local S obj;
thread_local int plain = 3;

int
f ()
{
  return dyn + obj.v + plain;
}

// { dg-final { scan-assembler {adrp\tx0, _obj@TLVPPAGE\n\tldr\tx0, \[x0, _obj@TLVPPAGEOFF\]\n\tldr\tx16, \[x0\]\n\tblr\tx16\n} } }
// { dg-final { scan-assembler {adrp\tx0, ___tls_guard@TLVPPAGE\n} } }
// { dg-final { scan-assembler {bl\t__tlv_atexit\n} } }
// { dg-final { scan-assembler {\.tbss\t___tls_guard\$tlv\$init, 1, 0\n} } }
// { dg-final { scan-assembler {_plain\$tlv\$init:\n\t\.long\t3\n} } }
// { dg-final { scan-assembler-not {emutls} } }
