/* Test that a structure with an enumeration is returned in memory, as Clang does,
   and an integer one in r0.  */
/* This is the APCS; armv7k uses AAPCS16.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O1 -marm -std=gnu99" } */

enum E { A, B };
struct S1 { enum E e; };
struct S2 { int i; };

struct S1 f1 (int x) { struct S1 s = { x }; return s; }
struct S2 f2 (int x) { struct S2 s = { x }; return s; }

/* f1 stores through r0, f2 returns in r0.  */
/* { dg-final { scan-assembler-times "str\tr1, \\\[r0\\\]" 1 } } */
/* { dg-final { scan-assembler-times "bx\tlr" 2 } } */
