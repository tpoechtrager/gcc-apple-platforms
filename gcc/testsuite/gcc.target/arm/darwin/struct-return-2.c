/* Test that a structure of empty structures is not returned in memory,
   as Clang does: the caller passes no result address.  */
/* { dg-do compile } */
/* { dg-options "-O1 -marm -std=gnu99" } */

struct E1 { };
struct E2 { struct E1 a; struct E1 b; };

struct E2 g (void);
int h (int x) { g (); return x; }

/* A result address would be set up in r0 with an add from sp.  */
/* { dg-final { scan-assembler-not "add\tr0, sp" } } */
