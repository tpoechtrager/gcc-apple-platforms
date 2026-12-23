// Test that #pragma pack and the packed attribute do not apply to a bit-field that
// is wider than its type, as in Clang.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof -w" }

#pragma pack(push, 1)
struct A { char c; int i : 40; };
#pragma pack(pop)
struct __attribute__ ((packed)) B { char c; int i : 40; };
struct C { char c; int i : 40; };
union __attribute__ ((packed)) D { char c; int i : 40; };
static_assert (sizeof (A) == 12 && alignof (A) == 4, "A");
static_assert (sizeof (B) == 12 && alignof (B) == 4, "B");
static_assert (sizeof (C) == 12 && alignof (C) == 4, "C");
static_assert (sizeof (D) == 8 && alignof (D) == 4, "D");

// Clang only uses a 128-bit type on arm64.
struct E { char c; int i : 140; };
#if defined __aarch64__
static_assert (sizeof (E) == 48 && alignof (E) == 16, "E");
#elif defined __x86_64__ || defined __ARM_ARCH_7K__
static_assert (sizeof (E) == 32 && alignof (E) == 8, "E");
#else
static_assert (sizeof (E) == 24 && alignof (E) == 4, "E");
#endif
