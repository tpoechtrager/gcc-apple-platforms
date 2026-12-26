/* With -fno-rtti, typeinfo is only used for exceptions.  Like Clang, emit a
   hidden and marked copy also for a class with a key function.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-fno-rtti" } */

struct Key { virtual void f (); };
void Key::f () {}
struct KeyElsewhere { virtual void f (); };

void
fn (int i)
{
  if (i)
    throw Key ();
  throw KeyElsewhere ();
}

/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI3Key\n} } } */
/* { dg-final { scan-assembler {\.weak_definition[ \t]+__ZTI3Key\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS3Key-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI12KeyElsewhere\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS12KeyElsewhere-9223372036854775808\n} } } */
