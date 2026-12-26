/* Clang hides the typeinfo that every translation unit emits and sets the most
   significant bit of the pointer to its name, so that libc++ compares the
   names.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-std=c++17" } */

#include <typeinfo>

struct NoKey { virtual ~NoKey () {} };
struct Key { virtual void f (); };
void Key::f () {}
struct __attribute__ ((visibility ("hidden"))) Hidden { virtual ~Hidden () {} };
struct __attribute__ ((visibility ("default"))) Default { int i; };
enum __attribute__ ((visibility ("hidden"))) HiddenEnum { e1 };
enum Enum { e2 };
struct Incomplete;
namespace { struct Anon { virtual ~Anon () {} }; }

template <class T> struct Dynamic { virtual ~Dynamic () {} };
template struct Dynamic<int>;
extern template struct Dynamic<long>;
template <class T> struct Static { T t; };
template struct Static<int>;
template <class T> struct Special { };
template <> struct Special<int> { virtual void f (); };
void Special<int>::f () {}

const std::type_info *types[] = {
  &typeid (NoKey), &typeid (Key), &typeid (Hidden), &typeid (Default),
  &typeid (HiddenEnum), &typeid (Enum), &typeid (Incomplete *), &typeid (Anon),
  &typeid (Dynamic<int>), &typeid (Dynamic<long>), &typeid (Dynamic<char>),
  &typeid (Dynamic<HiddenEnum>), &typeid (Static<int>), &typeid (Special<int>),
  &typeid (int **), &typeid (int *)
};

/* Hidden and marked.  */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI5NoKey\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTS5NoKey\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS5NoKey-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI7Default\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS7Default-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI4Enum\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS4Enum-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI7DynamicIcE\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS7DynamicIcE-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTI6StaticIiE\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS6StaticIiE-9223372036854775808\n} } } */
/* { dg-final { scan-assembler {\.private_extern[ \t]+__ZTIPPi\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTSPPi-9223372036854775808\n} } } */

/* An explicit instantiation is exported and marked.  */
/* { dg-final { scan-assembler {\.globl[ \t]+__ZTI7DynamicIiE\n} } } */
/* { dg-final { scan-assembler-not {\.private_extern[ \t]+__ZT[IS]7DynamicIiE\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS7DynamicIiE-9223372036854775808\n} } } */
/* { dg-final { scan-assembler-not {__ZTS7DynamicIlE} } } */

/* Classes with a key function are exported and not marked.  */
/* { dg-final { scan-assembler {\.globl[ \t]+__ZTI3Key\n} } } */
/* { dg-final { scan-assembler-not {\.private_extern[ \t]+__ZT[IS]3Key\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS3Key\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS7SpecialIiE\n} } } */

/* Hidden types are not marked.  */
/* { dg-final { scan-assembler {\.quad\t__ZTS6Hidden\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS10HiddenEnum\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTS7DynamicI10HiddenEnumE\n} } } */

/* { dg-final { scan-assembler {\.quad\t__ZTSN12_GLOBAL__N_14AnonE\n} } } */
/* { dg-final { scan-assembler {\.quad\t__ZTSP10Incomplete-9223372036854775808\n} } } */
/* { dg-final { scan-assembler-not {__ZTSPi\n} } } */
