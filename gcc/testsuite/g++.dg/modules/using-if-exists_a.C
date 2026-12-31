// { dg-additional-options "-fmodules" }
// The attribute of a dependent using-declaration is streamed.

export module using_if_exists;
// { dg-module-cmi using_if_exists }

export struct Empty {};
export struct Full { void mf (); };

namespace NS {}
export using ::Empty __attribute__((using_if_exists));
using NS::nope __attribute__((using_if_exists));

export template<class B>
struct Dependent : B
{
  using B::mf __attribute__((using_if_exists));
};
