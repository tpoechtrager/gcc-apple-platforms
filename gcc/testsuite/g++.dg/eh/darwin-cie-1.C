// The CIE of __eh_frame must save the return address twice, so that ld64
// does not make compact unwind information from the FDEs of GCC.  On arm64
// the saves are taken back.
// { dg-do compile { target *-*-darwin* } }
// { dg-additional-options "-fno-dwarf2-cfi-asm" }

void g ();
void f () { try { g (); } catch (int) { } }

// { dg-final { scan-assembler {\t.byte\t0x90(,|\n\t.uleb128 )0x1\n\t.byte\t0x90,0x1\n} { target { { i?86-*-darwin* x86_64-*-darwin* } && lp64 } } } }
// { dg-final { scan-assembler {\t.byte\t0x88(,|\n\t.uleb128 )0x1\n\t.byte\t0x88,0x1\n} { target { { i?86-*-darwin* x86_64-*-darwin* } && ilp32 } } } }
// { dg-final { scan-assembler {\t.byte\t0x9e,0x1,0x9e,0x1,0x8,0x1e\n} { target { aarch64*-*-darwin* arm64*-*-darwin* } } } }
