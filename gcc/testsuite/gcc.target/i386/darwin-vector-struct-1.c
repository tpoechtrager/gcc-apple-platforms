/* The stack slot of a structure has 16 bytes if it holds a 128-bit vector
   itself or in a member structure, and 4 bytes otherwise, as with Clang.  */
/* { dg-do compile { target { ia32 && *-*-darwin* } } } */
/* { dg-options "-O2 -mno-avx -maccumulate-outgoing-args" } */

typedef int v4si __attribute__ ((vector_size (16)));
typedef int v8si __attribute__ ((vector_size (32)));

struct wide { char c; v8si v; };
struct array { char c; v4si v[3]; };
struct nested { char c; struct { v4si x; v4si y[3]; } s; };

extern void g_wide (int, struct wide, int);
extern void g_array (int, struct array, int);
extern void g_nested (int, struct nested, int);

/* The argument behind the structure shows where the structure ends.  */

void
f_wide (struct wide *p)
{
  g_wide (1, *p, 11);
}

void
f_array (struct array *p)
{
  g_array (1, *p, 12);
}

void
f_nested (struct nested *p)
{
  g_nested (1, *p, 13);
}

/* { dg-final { scan-assembler "movl\t\\\$11, 52\\(%esp\\)" } } */
/* { dg-final { scan-assembler "movl\t\\\$12, 68\\(%esp\\)" } } */
/* { dg-final { scan-assembler "movl\t\\\$13, 96\\(%esp\\)" } } */
