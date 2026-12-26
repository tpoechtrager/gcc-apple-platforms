/* -fvisibility=hidden also applies to enumerations, but not to types that are
   not declared.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-fvisibility=hidden" } */

#include <typeinfo>

struct S { int i; };
enum E { e1 };
enum __attribute__ ((visibility ("default"))) D { e2 };
struct __attribute__ ((visibility ("default"))) N { enum M { e3 }; };

const std::type_info *types[] = {
  &typeid (S), &typeid (E), &typeid (E *), &typeid (D), &typeid (N::M),
  &typeid (int **)
};

/* { dg-final { scan-assembler {\.quad\t__ZTS1S\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS1E\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI1E\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTSP1E\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS1D-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTSN1N1ME-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTSPPi-9223372036854775808\n} } } */
