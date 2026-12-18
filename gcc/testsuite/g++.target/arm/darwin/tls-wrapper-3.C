// Test the variables that other translation units access directly or that
// several translation units define: a constinit variable is exported
// together with its wrapper, an inline variable is weak and its wrapper is
// hidden, and the visibility of a variable goes to its wrapper.
// { dg-do compile { target { ! armv7k-*-darwin* } } }
// { dg-options "-O0 -std=c++20 -mthumb -march=armv7-a -mios-version-min=9.0" }

struct S { S (); ~S (); int x; };
constinit thread_local int c = 3;
extern constinit thread_local int ec;
inline thread_local S in;
thread_local int h __attribute__ ((visibility ("hidden"))) = 4;
template <class T> struct A { static thread_local T v; };
template <class T> thread_local T A<T>::v;

int
f ()
{
  return c + ec + in.x + h + A<int>::v;
}

// { dg-final { scan-assembler {\.globl _c\n} } }
// { dg-final { scan-assembler {\.globl __ZTW1c\n} } }
// { dg-final { scan-assembler-not {__ZTW2ec} } }
// { dg-final { scan-assembler {\.globl _in\n\t\.weak_definition _in\n} } }
// { dg-final { scan-assembler {\.private_extern __ZTW2in\n} } }
// { dg-final { scan-assembler {\.weak_definition __ZTW2in\n} } }
// { dg-final { scan-assembler {\.private_extern __ZTW1h\n} } }
// { dg-final { scan-assembler-not {\.private_extern _h\n} } }
// { dg-final { scan-assembler-not {\.globl _h\n} } }
// { dg-final { scan-assembler {\.globl __ZN1AIiE1vE\n\t\.weak_definition __ZN1AIiE1vE\n} } }
