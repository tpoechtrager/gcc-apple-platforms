/* Test that the code of C++ stays in __text: static initializers,
   templates, inline functions and thunks.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */

extern int g (int);

struct A { A () { g (1); } ~A () { g (2); } virtual int f () { return g (3); } };
struct B { virtual int h () { return g (4); } };
struct C : A, B { int h () { return g (5); } };

A a;
template <class T> T tmpl (T x) { return x + g (6); }
inline int __attribute__ ((cold)) inline_cold (int x) { return g (x); }
int use (C *c, B *b) { return tmpl (1) + c->h () + b->h () + inline_cold (3); }

int
main ()
{
  throw 1;
}

/* { dg-final { scan-assembler-not "__text_cold" } } */
/* { dg-final { scan-assembler-not "__text_startup" } } */
/* { dg-final { scan-assembler-not "__text_hot" } } */
/* { dg-final { scan-assembler-not "__text_exit" } } */
