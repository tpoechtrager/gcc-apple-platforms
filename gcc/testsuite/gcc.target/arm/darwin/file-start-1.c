/* Test that the assembly file has no directives that the assembler of Darwin
   does not know.  */
/* { dg-do compile } */

int f (int x)
{
  return x + 1;
}

/* { dg-final { scan-assembler "\\.syntax unified" } } */
/* { dg-final { scan-assembler-not "\\.arch|\\.fpu|\\.cpu|\\.eabi_attribute|\\.type|\\.size|\\.fnstart|\\.fnend" } } */
