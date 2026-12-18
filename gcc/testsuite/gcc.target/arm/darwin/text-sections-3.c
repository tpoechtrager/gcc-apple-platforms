/* Test that a section attribute of the user is kept.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */

int __attribute__ ((section ("__TEXT,__mysect"))) user_fn (int x) { return x + 1; }
int __attribute__ ((cold, section ("__TEXT,__mycold"))) user_cold (int x) { return x + 2; }

/* { dg-final { scan-assembler "__TEXT,__mysect" } } */
/* { dg-final { scan-assembler "__TEXT,__mycold" } } */
/* { dg-final { scan-assembler-not "__text_cold" } } */
