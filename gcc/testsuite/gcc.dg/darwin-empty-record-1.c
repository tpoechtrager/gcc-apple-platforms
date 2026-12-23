/* Darwin does not pass a structure with only unnamed bit-fields, as Clang
   does: a function reads the argument that follows it from the place of the
   first one.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-options "-O2 -w" } */

struct S { int : 28; };
struct T { struct S s[2]; int : 3; };
struct L { int : 32; int : 32; int : 32; int : 32; int : 32; };

__attribute__ ((noipa)) int f1 (struct S s, int b) { return b; }
__attribute__ ((noipa)) int f2 (struct T s, int b) { return b; }
__attribute__ ((noipa)) int f3 (struct L s, int b) { return b; }
__attribute__ ((noipa)) struct L f4 (int b) { struct L s; return s; }

int
main (void)
{
  struct L l;

  if (((int (*) (int)) f1) (42) != 42
      || ((int (*) (int)) f2) (43) != 43
      || ((int (*) (int)) f3) (44) != 44)
    __builtin_abort ();
  l = f4 (1);
  return 0;
}
