/* Test that a structure with a vector of 64-bit elements that is passed in
   registers is stored in the frame without an internal error: the alignment
   of the mode of the vector is that of a word, not twice that of its element.  */
/* { dg-do compile } */
/* { dg-options "-O0 -marm" } */

typedef long long v2di __attribute__ ((vector_size (16)));
typedef double v2df __attribute__ ((vector_size (16)));
struct S { v2di a; };
struct T { v2df a; };
extern struct S s;
extern struct T t;

void f (struct S arg)
{
  if (arg.a[0] != s.a[0])
    __builtin_abort ();
}

void g (struct T arg)
{
  if (arg.a[0] != t.a[0])
    __builtin_abort ();
}
