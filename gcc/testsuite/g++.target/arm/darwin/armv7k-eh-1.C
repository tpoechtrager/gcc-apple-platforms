// Test that exceptions use DWARF unwind tables, the personality routine of
// the C++ ABI and the section of the tables for it.
// { dg-do compile }
// { dg-options "-arch armv7k -O2" }

#ifdef __USING_SJLJ_EXCEPTIONS__
#error "SJLJ exceptions"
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

// { dg-final { scan-assembler-not "__Unwind_SjLj" } }
// { dg-final { scan-assembler "___gxx_personality_v0" } }
// { dg-final { scan-assembler "\\.section __TEXT,__gcc_except_tab" } }
// { dg-final { scan-assembler "\\.section __TEXT,__eh_frame" } }
