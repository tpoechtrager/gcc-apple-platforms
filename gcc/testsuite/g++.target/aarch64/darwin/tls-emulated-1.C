// Test that -femulated-tls gives emutls for C++ thread_local variables.
// { dg-do compile { target { aarch64-*-darwin* && lp64 } } }
// { dg-options "-O2 -mios-version-min=15.0 -femulated-tls" }

struct S { int v; S (); ~S (); };
thread_local S obj;

int
f ()
{
  return obj.v;
}

// { dg-final { scan-assembler {___emutls_get_address} } }
// { dg-final { scan-assembler-not {TLVP|__thread_vars} } }
