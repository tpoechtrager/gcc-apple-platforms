// Test when the tail padding of a base class is reused on Darwin.  Clang uses
// the rules of POD of C++11 on arm64, arm64_32 and armv7k, and those of C++98 on
// the other targets.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

#if defined __aarch64__ || defined __ARM_ARCH_7K__
#define CXX11 1
#else
#define CXX11 0
#endif

// The size is 12 if B is a POD, and 8 if D::d is in the tail padding of B.
#define CHECK(B, POD) \
  struct D##B : B { char d; }; \
  static_assert (sizeof (D##B) == ((POD) ? 12 : 8), #B)

struct Pod { int i; char c; };
CHECK (Pod, true);

class PrivateMembers { int i; char c; };
CHECK (PrivateMembers, CXX11);
class MixedAccess { int i; public: char c; };
CHECK (MixedAccess, false);
struct Empty { };
struct WithBase : Empty { int i; char c; };
CHECK (WithBase, CXX11);

// Without a default constructor, or with a nontrivial one.
struct MoveOnly { MoveOnly (MoveOnly &&) = default; int i; char c; };
CHECK (MoveOnly, false);
struct CopyOnly { CopyOnly (const CopyOnly &) = default; int i; char c; };
CHECK (CopyOnly, false);
struct FromInt { FromInt (int); int i; char c; };
CHECK (FromInt, false);
struct UserCtor { UserCtor () { } int i; char c; };
CHECK (UserCtor, false);
struct Initializer { int i = 0; char c; };
CHECK (Initializer, false);

// Trivial classes with user-declared special members.
struct DefaultedCtor { DefaultedCtor () = default; int i; char c; };
CHECK (DefaultedCtor, CXX11);
struct DefaultedDtor { ~DefaultedDtor () = default; int i; char c; };
CHECK (DefaultedDtor, CXX11);
struct DefaultedCopy
{
  DefaultedCopy &operator= (const DefaultedCopy &) = default;
  int i;
  char c;
};
CHECK (DefaultedCopy, CXX11);
struct DefaultedMove
{
  DefaultedMove &operator= (DefaultedMove &&) = default;
  int i;
  char c;
};
CHECK (DefaultedMove, CXX11);
struct DeletedCtor { DeletedCtor () = delete; int i; char c; };
CHECK (DeletedCtor, CXX11);
struct AnotherCtor { AnotherCtor () = default; AnotherCtor (int); int i; char c; };
CHECK (AnotherCtor, CXX11);
struct CtorTemplate
{
  CtorTemplate () = default;
  template <typename T> CtorTemplate (T);
  int i;
  char c;
};
CHECK (CtorTemplate, CXX11);

// A member with a nontrivial move function only matters if the class has that
// function itself.
struct UserMove { UserMove () = default; UserMove &operator= (UserMove &&); };
struct NoMove { ~NoMove () = default; UserMove m; int i; char c; };
struct DNoMove : NoMove { char d; };
static_assert (sizeof (DNoMove) == (CXX11 ? 16 : 12), "NoMove");
struct ImplicitMove { UserMove m; int i; char c; };
struct DImplicitMove : ImplicitMove { char d; };
static_assert (sizeof (DImplicitMove) == 12, "ImplicitMove");
struct DefaultedMoveMember
{
  DefaultedMoveMember &operator= (DefaultedMoveMember &&) = default;
  UserMove m;
  int i;
  char c;
};
struct DDefaultedMoveMember : DefaultedMoveMember { char d; };
static_assert (sizeof (DDefaultedMoveMember) == 12, "DefaultedMoveMember");
struct UserMoveCtor { UserMoveCtor () = default; UserMoveCtor (UserMoveCtor &&); };
struct NoMoveCtor
{
  NoMoveCtor () = default;
  NoMoveCtor &operator= (const NoMoveCtor &) = default;
  UserMoveCtor m;
  int i;
  char c;
};
struct DNoMoveCtor : NoMoveCtor { char d; };
static_assert (sizeof (DNoMoveCtor) == (CXX11 ? 16 : 12), "NoMoveCtor");

// Other member functions do not matter.
struct OtherAssignment { OtherAssignment &operator= (int); int i; char c; };
CHECK (OtherAssignment, true);

struct Reference { int &r; int i; char c; };
struct DReference : Reference { char d; };
static_assert (sizeof (DReference) == 2 * sizeof (void *)
	       + (sizeof (void *) == 4 ? 4 : 0), "Reference");
struct NonPodMember { [[no_unique_address]] FromInt m; };
CHECK (NonPodMember, false);

// Standard layout by the rules of C++11: an unnamed bit-field is no member.
struct UnnamedBitField { int : 8; };
struct BaseBitField : UnnamedBitField { int i; char c; };
struct DBaseBitField : BaseBitField { char d; };
static_assert (sizeof (DBaseBitField) == (CXX11 ? 16 : 12), "BaseBitField");
// Repeated empty bases are allowed.
struct E1 : Empty { };
struct E2 : Empty { };
struct RepeatedBase : E1, E2 { int i; char c; };
CHECK (RepeatedBase, CXX11);
// The first member has the type of a base.
struct SameTypeFirst : Empty { Empty e; char x; int i; char c; };
struct DSameTypeFirst : SameTypeFirst { char d; };
static_assert (sizeof (DSameTypeFirst) == 12, "SameTypeFirst");

template <typename T> struct Template { Template () = default; T i; char c; };
typedef Template<int> TemplateInt;
CHECK (TemplateInt, CXX11);

// { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } }
