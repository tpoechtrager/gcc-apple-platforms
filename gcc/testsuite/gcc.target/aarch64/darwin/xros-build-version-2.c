/* Test that the assembly file of the visionOS Simulator has no build version
   directive: the assembler of LLVM does not know one for it.  The assembler
   gets the platform from its options.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.1.1-simulator" } */

int dummy;

/* { dg-final { scan-assembler-not "build_version|macosx_version_min" } } */
