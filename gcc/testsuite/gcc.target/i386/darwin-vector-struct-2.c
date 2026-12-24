/* A structure with the mode of a 32-byte vector or of __float128 is pushed to
   a 4-byte slot, which needs an unaligned move.  */
/* { dg-do compile { target { ia32 && *-*-darwin* } } } */
/* { dg-options "-O2 -mavx -mpush-args -mno-accumulate-outgoing-args" } */

typedef int v8si __attribute__ ((vector_size (32)));

struct one { v8si v; };
struct quad { __float128 q; };

extern void g (int, struct one, int);
extern void g_quad (int, struct quad, int);

void
f (struct one *p)
{
  g (1, *p, 2);
}

void
f_quad (struct quad *p)
{
  g_quad (1, *p, 2);
}

/* { dg-final { scan-assembler "vmovdqu\t%ymm\[0-9\], \\(%esp\\)" } } */
/* { dg-final { scan-assembler-not "vmovdqa\t%ymm\[0-9\], \\(%esp\\)" } } */
/* { dg-final { scan-assembler "vmov(?:ups|dqu)\t%xmm\[0-9\], \\(%esp\\)" } } */
/* { dg-final { scan-assembler-not "vmov(?:aps|dqa)\t%xmm\[0-9\], \\(%esp\\)" } } */
