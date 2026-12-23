/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-std=gnu11" } */

#define OFFSET(T, F) __builtin_offsetof (T, F)
#define LAYOUT(T, S, A) \
  _Static_assert (sizeof (T) == (S) && _Alignof (T) == (A), #T)

struct narrow { char head; unsigned int bits : 1; char tail; };
LAYOUT (struct narrow, 3, 1);
_Static_assert (OFFSET (struct narrow, tail) == 2, "narrow tail");

struct cross { unsigned char head : 7; unsigned int bits : 32; char tail; };
LAYOUT (struct cross, 6, 1);
_Static_assert (OFFSET (struct cross, tail) == 5, "cross tail");

union bits { unsigned int member : 16; unsigned long long : 21; };
LAYOUT (union bits, 3, 1);

struct zero_char { char head; unsigned char : 0; char tail; };
LAYOUT (struct zero_char, 8, 4);
_Static_assert (OFFSET (struct zero_char, tail) == 4, "zero_char tail");

struct zero_long_long { char head; unsigned long long : 0; char tail; };
LAYOUT (struct zero_long_long, 16, 8);
_Static_assert (OFFSET (struct zero_long_long, tail) == 8,
		"zero_long_long tail");

struct leading_zero { unsigned short : 0; char member; };
LAYOUT (struct leading_zero, 4, 4);
_Static_assert (OFFSET (struct leading_zero, member) == 0,
		"leading_zero member");

struct trailing_zero { char member; unsigned short : 0; };
LAYOUT (struct trailing_zero, 4, 4);

union zero_bits { unsigned short : 0; unsigned int member : 1; };
LAYOUT (union zero_bits, 4, 4);

struct __attribute__ ((packed)) packed_zero
{
  char head;
  unsigned short : 0;
  char tail;
};
LAYOUT (struct packed_zero, 8, 4);
_Static_assert (OFFSET (struct packed_zero, tail) == 4, "packed_zero tail");

#pragma pack(push, 1)
struct pragma_zero { char head; unsigned long long : 0; char tail; };
#pragma pack(pop)
LAYOUT (struct pragma_zero, 16, 8);
_Static_assert (OFFSET (struct pragma_zero, tail) == 8, "pragma_zero tail");

struct aligned_bit
{
  char head;
  unsigned int bits : 1 __attribute__ ((aligned (8)));
  char tail;
};
LAYOUT (struct aligned_bit, 16, 8);
_Static_assert (OFFSET (struct aligned_bit, tail) == 9, "aligned_bit tail");
