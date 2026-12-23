// Test that Clang's rules of POD also decide about the tail padding of a class with
// the alignas specifier.  Clang lays out such a class before it marks its
// defaulted special members as trivial, except for a move assignment operator.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

#if defined __aarch64__ || defined __ARM_ARCH_7K__
#define CXX11 1
#else
#define CXX11 0
#endif

// The size is 32 if B is a POD, and 16 if D::d is in the tail padding of B.
#define CHECK(B, POD) \
  struct D##B : B { int d; }; \
  static_assert (sizeof (D##B) == ((POD) ? 32 : 16), #B)

struct alignas (16) Pod { int i; };
CHECK (Pod, true);
struct alignas (16) Ctor { Ctor () = default; int i; };
CHECK (Ctor, false);
struct alignas (16) DeletedCtor { DeletedCtor () = delete; int i; };
CHECK (DeletedCtor, false);
struct alignas (16) Copy { Copy () = default; Copy (const Copy &) = default; int i; };
CHECK (Copy, false);
struct alignas (16) Dtor { ~Dtor () = default; int i; };
CHECK (Dtor, false);
struct alignas (16) CopyAssign
{
  CopyAssign &operator= (const CopyAssign &) = default;
  int i;
};
CHECK (CopyAssign, false);
struct alignas (16) MoveAssign
{
  MoveAssign &operator= (MoveAssign &&) = default;
  int i;
};
CHECK (MoveAssign, CXX11);

// The aligned attribute and an alignas specifier on a member are different.
struct __attribute__ ((aligned (16))) GnuAligned { GnuAligned () = default; int i; };
CHECK (GnuAligned, CXX11);
struct [[gnu::aligned (16)]] StdAligned { StdAligned () = default; int i; };
CHECK (StdAligned, CXX11);
struct MemberAligned { MemberAligned () = default; alignas (16) int i; };
CHECK (MemberAligned, CXX11);

// The class is still trivial for a class that contains it.
struct Container { Ctor m; int i; };
struct DContainer : Container { int d; };
static_assert (sizeof (DContainer) == (CXX11 ? 48 : 32), "Container");

template <int N> struct alignas (N) Dependent { Dependent () = default; int i; };
typedef Dependent<16> Dependent16;
CHECK (Dependent16, false);
template <int N> struct alignas (16) Constant { Constant () = default; int i; };
typedef Constant<1> Constant1;
CHECK (Constant1, false);

// A defaulted move assignment operator counts as trivial even if it is not.
struct NontrivialMove { NontrivialMove &operator= (NontrivialMove &&); };
struct alignas (16) MoveAssign2 : NontrivialMove
{
  MoveAssign2 &operator= (MoveAssign2 &&) = default;
  int i;
};
CHECK (MoveAssign2, CXX11);
struct __attribute__ ((aligned (16))) MoveAssign3 : NontrivialMove
{
  MoveAssign3 &operator= (MoveAssign3 &&) = default;
  int i;
};
CHECK (MoveAssign3, false);
