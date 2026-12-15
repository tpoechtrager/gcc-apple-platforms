/* Runs the helper functions of libgcc and compiler-rt on the same random values and
   prints hex results, one group per line prefix.  The output of the GCC build with
   libgcc.a must equal that of the Clang build with compiler-rt.  */
#include <stdio.h>
#include <string.h>
#include <complex.h>

typedef unsigned int u32;
typedef int s32;
typedef unsigned long long u64;
typedef long long s64;

static u64 state = 88172645463325252ULL;
static u64
rnd (void)
{
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
}

/* Random values of random magnitude, so that small divisors and
   near-equal operands occur often.  */
static u32
r32 (void)
{
  u32 v = (u32) rnd ();
  switch ((rnd () >> 20) & 7)
    {
    case 0: return v & 0xf;
    case 1: return v & 0xff;
    case 2: return v & 0xffff;
    case 3: return v >> 20;
    case 4: return 0x80000000u + (v & 3);
    case 5: return 0xffffffffu - (v & 3);
    default: return v;
    }
}

static u64
r64 (void)
{
  u64 v = rnd ();
  switch ((rnd () >> 20) & 7)
    {
    case 0: return v & 0xff;
    case 1: return v & 0xffffffffULL;
    case 2: return v >> 40;
    case 3: return 0x8000000000000000ULL + (v & 3);
    case 4: return ~0ULL - (v & 3);
    default: return v;
    }
}

static u32 fbits (float f) { u32 u; memcpy (&u, &f, 4); return u; }
static u64 dbits (double d) { u64 u; memcpy (&u, &d, 8); return u; }

#define V(x) ((x) = *(volatile __typeof__ (x) *) &(x))

int
main (void)
{
  int i;
  for (i = 0; i < 4000; i++)
    {
      volatile u32 a = r32 (), b = r32 ();
      volatile s32 sa = (s32) r32 (), sb = (s32) r32 ();
      if (b == 0) b = 1;
      if (sb == 0) sb = 3;
      if (sa == -2147483647 - 1 && sb == -1) sb = 2;
      printf ("d32 %x %x %x %x %x %x %x %x\n", a / b, a % b, (u32) (sa / sb),
	      (u32) (sa % sb), (u32) (sa / 7), (u32) (sa % 10), a / 1000, a % 255);
    }
  for (i = 0; i < 4000; i++)
    {
      volatile u64 a = r64 (), b = r64 ();
      volatile s64 sa = (s64) r64 (), sb = (s64) r64 ();
      volatile unsigned n = (unsigned) rnd () & 63;
      if (b == 0) b = 1;
      if (sb == 0) sb = 5;
      if (sa == (-9223372036854775807LL - 1) && sb == -1) sb = 2;
      printf ("d64 %llx %llx %llx %llx\n", a / b, a % b, (u64) (sa / sb), (u64) (sa % sb));
      printf ("m64 %llx %llx %llx %llx %llx\n", a * b, a << n, a >> n,
	      (u64) (sa >> n), (u64) (sa * 3));
    }
  for (i = 0; i < 3000; i++)
    {
      volatile s64 sa = (s64) r64 ();
      volatile u64 ua = r64 ();
      volatile double d = (double) (s64) r64 () / (double) (1 << (rnd () & 15));
      volatile float f = (float) d;
      volatile double small = (double) (s32) r32 () * 1.5;
      printf ("cv %llx %llx %x %x ", dbits ((double) sa), dbits ((double) ua),
	      fbits ((float) sa), fbits ((float) ua));
      printf ("%llx %llx %llx %llx ", (u64) (s64) small, (u64) (u64) (small < 0 ? -small : small),
	      (u64) (s64) (f / 3), (u64) (u64) (f < 0 ? -f / 5 : f / 5));
      printf ("%llx\n", (u64) (s64) d);
    }
  for (i = 0; i < 4000; i++)
    {
      volatile u32 a = r32 ();
      volatile u64 b = r64 ();
      printf ("bit %x %x %x %x %x %x %x %x %x %x %x\n", (u32) __builtin_popcount (a),
	      (u32) __builtin_popcountll (b), (u32) __builtin_parity (a),
	      (u32) __builtin_parityll (b), a ? (u32) __builtin_clz (a) : 99,
	      b ? (u32) __builtin_clzll (b) : 99, a ? (u32) __builtin_ctz (a) : 99,
	      b ? (u32) __builtin_ctzll (b) : 99, (u32) __builtin_bswap32 (a),
	      (u32) (__builtin_bswap64 (b) >> 32), (u32) __builtin_ffs (a));
    }
  for (i = 0; i < 2000; i++)
    {
      volatile double x = (double) (s32) r32 () / 65536.0;
      volatile float xf = (float) x;
      volatile int e = (int) (rnd () % 17) - 8;
      printf ("pow %llx %x\n", dbits (__builtin_powi (x / 4096, e)), fbits (__builtin_powif (xf / 4096, e)));
    }
  for (i = 0; i < 2000; i++)
    {
      volatile double ar = (double) (s32) r32 () / 1024, ai = (double) (s32) r32 () / 1024;
      volatile double br = (double) (s32) r32 () / 1024, bi = (double) (s32) r32 () / 1024;
      volatile float cr = (float) ar, ci = (float) ai, dr = (float) br, di = (float) bi;
      double _Complex za = ar + ai * 1.0i, zb = br + bi * 1.0i, zm, zd;
      float _Complex wa = cr + ci * 1.0fi, wb = dr + di * 1.0fi, wm, wd;
      zm = za * zb; zd = za / zb; wm = wa * wb; wd = wa / wb;
      printf ("cx %llx %llx %llx %llx %x %x %x %x %llx %llx %llx %llx\n", dbits (__real__ zm), dbits (__imag__ zm),
	      dbits (__real__ zd), dbits (__imag__ zd), fbits (__real__ wm), fbits (__imag__ wm),
	      fbits (__real__ wd), fbits (__imag__ wd), dbits (ar), dbits (ai), dbits (br), dbits (bi));
    }
  for (i = 0; i < 65536; i += 7)
    {
      unsigned short b = (unsigned short) i;
      __fp16 h;
      memcpy (&h, &b, 2);
      volatile float f = h;
      printf ("hf %x %x\n", i, fbits (f));
    }
  for (i = 0; i < 6000; i++)
    {
      u32 w = (u32) rnd ();
      float f;
      double d;
      __fp16 h, k;
      unsigned short hb, kb;
      /* Concentrate on the range of half precision and its edges.  */
      if (i & 1)
	w = (w & 0x807fffff) | ((u32) (96 + (rnd () % 64)) << 23);
      memcpy (&f, &w, 4);
      d = (double) f + (double) (s32) r32 () * 1e-12;
      h = (__fp16) f;
      k = (__fp16) d;
      memcpy (&hb, &h, 2);
      memcpy (&kb, &k, 2);
      printf ("th %x %x %x\n", w, hb, kb);
    }
  return 0;
}
