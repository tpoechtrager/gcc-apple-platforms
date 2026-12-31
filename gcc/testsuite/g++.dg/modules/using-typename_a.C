// An exported class template with a dependent "using typename".  Writing the
// module ICEd in dependent_type_p.
// { dg-additional-options "-fmodules" }

export module using_typename;
// { dg-module-cmi using_typename }

export struct Base { typedef int mt; };
export struct Empty {};

export template<class B>
struct D : B
{
  using typename B::mt;
  mt get () { return mt (); }
};

export template<class B>
struct U : B
{
  using typename B::mt __attribute__((using_if_exists));
};

export template<class... Bs>
struct P : Bs...
{
  using typename Bs::mt...;
};
