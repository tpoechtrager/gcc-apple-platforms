// Test that the wrapper of a thread_local variable can be compiled in ARM
// mode with optimization.  The wrapper keeps r1 to r12, so the epilogue of
// a leaf wrapper has to restore ip, which is not the frame setup register
// there.  This used to be an ICE in output_return_instruction.
// { dg-do compile { target arm*-*-darwin* } }
// { dg-options "-O2 -marm" }
// { dg-additional-options "-mios-version-min=9.0" { target { ! armv7k-*-darwin* } } }
// { dg-additional-options "-mwatchos-version-min=2.0" { target armv7k-*-darwin* } }

thread_local int i;

int
f ()
{
  return i;
}

// The wrapper calls the descriptor with ip, and the call may change r9 and
// ip, so the wrapper saves them and returns with pop of r9, ip and pc.
// { dg-final { scan-assembler {\n__ZTW1i:\n} } }
// { dg-final { scan-assembler {push\t\{r9, ip, lr\}\n} } }
// { dg-final { scan-assembler {pop\t\{r9, ip, pc\}\n} } }
