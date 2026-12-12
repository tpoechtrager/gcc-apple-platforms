// Test that exceptions use the functions, the personality and the section of
// SJLJ exceptions.
// { dg-do compile }
// { dg-options "-O2 -marm" }

#ifndef __USING_SJLJ_EXCEPTIONS__
#error "no SJLJ exceptions"
#endif

extern void f ();

int g ()
{
  try
    {
      f ();
    }
  catch (int i)
    {
      return i;
    }
  return 0;
}

// { dg-final { scan-assembler "bl\t__Unwind_SjLj_Register" } }
// { dg-final { scan-assembler "bl\t__Unwind_SjLj_Unregister" } }
// { dg-final { scan-assembler "___gxx_personality_sj0" } }
// { dg-final { scan-assembler "\\.section __TEXT,__gcc_except_tab" } }
// { dg-final { scan-assembler "vpush.64\t{d8, d9, d10, d11, d12, d13, d14, d15}" } }
