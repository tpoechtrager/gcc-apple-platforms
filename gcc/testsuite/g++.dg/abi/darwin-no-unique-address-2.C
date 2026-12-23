// Test that an empty [[no_unique_address]] member ends a run of bit-fields, as in
// Clang.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

#if defined __arm__ || (defined __aarch64__ && !defined __LP64__)
// The declared type of a bit-field does not matter for its position.
#define BIT_FIELD_TYPE_MATTERS 0
#else
#define BIT_FIELD_TYPE_MATTERS 1
#endif

struct Empty { };

// The second bit-field starts at bit 8.
struct S
{
  unsigned int lo : 4;
  [[no_unique_address]] Empty e;
  unsigned int hi : 28;
};
static_assert (sizeof (S) == (BIT_FIELD_TYPE_MATTERS ? 8 : 5), "S");
struct T
{
  unsigned int lo : 4;
  [[no_unique_address]] Empty e;
  unsigned int hi : 2;
  char c;
};
static_assert (__builtin_offsetof (T, c) == 2, "T");

struct Reference { unsigned int lo : 4; unsigned int hi : 28; };
static_assert (sizeof (Reference) == 4, "Reference");

union U
{
  unsigned int lo : 4;
  [[no_unique_address]] Empty e;
  unsigned int hi : 28;
};
static_assert (sizeof (U) == 4, "U");
