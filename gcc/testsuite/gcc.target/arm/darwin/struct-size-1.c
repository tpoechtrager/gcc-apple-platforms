/* Test that structures are not padded to a multiple of 4 bytes: the structure
   size boundary of iOS is 8 bits.  */
/* { dg-do compile } */

struct c1 { char a; };
struct c2 { char a, b; };
struct c3 { char a, b, c; };
struct s1 { short a; char b; };

typedef char check_c1[sizeof (struct c1) == 1 ? 1 : -1];
typedef char check_c2[sizeof (struct c2) == 2 ? 1 : -1];
typedef char check_c3[sizeof (struct c3) == 3 ? 1 : -1];
typedef char check_s1[sizeof (struct s1) == 4 ? 1 : -1];
typedef char check_a1[__alignof__ (struct c3) == 1 ? 1 : -1];
