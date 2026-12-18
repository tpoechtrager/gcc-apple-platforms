// Test the wrappers of C++ thread_local variables with -femulated-tls, which
// follow the ABI of Clang as with the thread-local variables of Darwin, and
// the destructors, which use __cxa_thread_atexit.
// { dg-do compile { target { ! armv7k-*-darwin* } } }
// { dg-options "-O0 -femulated-tls -mthumb -march=armv7-a -mios-version-min=9.0" }

struct S { S (); ~S (); int x; };
thread_local int i = 5;
extern thread_local S es;
thread_local S s;

int
f ()
{
  return i + es.x + s.x;
}

// The ABI of Clang applies with -femulated-tls too: a wrapper _ZTW<name> for
// every variable with external linkage that this file defines, also without
// dynamic initialization, and an access to a variable that another file
// defines goes through the wrapper.  There is no init function _ZTH<name>
// and no access to the emutls control variable of the other file.
// { dg-final { scan-assembler {\.globl __ZTW1i\n} } }
// { dg-final { scan-assembler {\.globl __ZTW1s\n} } }
// { dg-final { scan-assembler-not {\.globl __ZTW2es\n} } }
// { dg-final { scan-assembler-not {\n__ZTW2es:\n} } }
// { dg-final { scan-assembler {(bl|call)\t__ZTW2es\n} } }
// { dg-final { scan-assembler-not {__ZTH} } }
// { dg-final { scan-assembler-not {___emutls_v\.es} } }
// { dg-final { scan-assembler {___emutls_get_address} } }
// { dg-final { scan-assembler {__cxa_thread_atexit} } }
// { dg-final { scan-assembler-not {__tlv_atexit} } }
// { dg-final { scan-assembler-not {TLVPPAGE} } }
