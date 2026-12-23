/* APCS does not return a structure with an _Atomic member in r0, as Clang
   does not.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O2" } */
/* { dg-final { scan-assembler {str\tr[0-9], \[r0\]} } } */

struct A { _Atomic int x; };

struct A
f (struct A *p)
{
  return *p;
}
