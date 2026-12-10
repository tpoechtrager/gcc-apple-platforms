/* Test that the constants of NEON vectors, which the compiler loads with vmov
   or vmvn and an immediate, have the right values: one for each class of
   immediates, in 64 and 128 bit vectors.  */
/* { dg-do run } */
/* { dg-options "-O2 -static -marm" } */

typedef unsigned int v2si __attribute__ ((vector_size (8)));
typedef unsigned int v4si __attribute__ ((vector_size (16)));
typedef unsigned short v4hi __attribute__ ((vector_size (8)));
typedef unsigned short v8hi __attribute__ ((vector_size (16)));
typedef unsigned char v8qi __attribute__ ((vector_size (8)));
typedef unsigned char v16qi __attribute__ ((vector_size (16)));
typedef unsigned long long v2di __attribute__ ((vector_size (16)));
typedef float v2sf __attribute__ ((vector_size (8)));
typedef float v4sf __attribute__ ((vector_size (16)));

extern void abort (void);
static int errors;

#define SPLAT2(V) V, V
#define SPLAT4(V) V, V, V, V
#define SPLAT8(V) SPLAT4 (V), SPLAT4 (V)
#define SPLAT16(V) SPLAT8 (V), SPLAT8 (V)

#define CHECK(NAME, TYPE, ELT, N, V)				\
  __attribute__ ((noinline)) static TYPE NAME (TYPE x)		\
  {								\
    return x + (TYPE) { SPLAT##N (V) };				\
  }								\
  static void check_##NAME (void)				\
  {								\
    volatile TYPE zero = { 0 };					\
    volatile TYPE v = NAME (zero);				\
    ELT e[N];							\
    int i;							\
    __builtin_memcpy (e, (void *) &v, sizeof e);		\
    for (i = 0; i < N; i++)					\
      if (e[i] != (ELT) (V))					\
	errors++;						\
  }

CHECK (i32_0_v2si, v2si, unsigned int, 2, 0xabu)
CHECK (i32_1_v4si, v4si, unsigned int, 4, 0xabu)
CHECK (i32_2_v2si, v2si, unsigned int, 2, 0xab00u)
CHECK (i32_3_v4si, v4si, unsigned int, 4, 0xab00u)
CHECK (i32_4_v2si, v2si, unsigned int, 2, 0xab0000u)
CHECK (i32_5_v4si, v4si, unsigned int, 4, 0xab0000u)
CHECK (i32_6_v2si, v2si, unsigned int, 2, 0xab000000u)
CHECK (i32_7_v4si, v4si, unsigned int, 4, 0xab000000u)
CHECK (i32_8_v2si, v2si, unsigned int, 2, 0xffffffabu)
CHECK (i32_9_v4si, v4si, unsigned int, 4, 0xffffffabu)
CHECK (i32_10_v2si, v2si, unsigned int, 2, 0xffffabffu)
CHECK (i32_11_v4si, v4si, unsigned int, 4, 0xffffabffu)
CHECK (i32_12_v2si, v2si, unsigned int, 2, 0xffabffffu)
CHECK (i32_13_v4si, v4si, unsigned int, 4, 0xffabffffu)
CHECK (i32_14_v2si, v2si, unsigned int, 2, 0xabffffffu)
CHECK (i32_15_v4si, v4si, unsigned int, 4, 0xabffffffu)
CHECK (i32_16_v2si, v2si, unsigned int, 2, 0xabffu)
CHECK (i32_17_v4si, v4si, unsigned int, 4, 0xabffu)
CHECK (i32_18_v2si, v2si, unsigned int, 2, 0xffffab00u)
CHECK (i32_19_v4si, v4si, unsigned int, 4, 0xffffab00u)
CHECK (i32_20_v2si, v2si, unsigned int, 2, 0xabffffu)
CHECK (i32_21_v4si, v4si, unsigned int, 4, 0xabffffu)
CHECK (i32_22_v2si, v2si, unsigned int, 2, 0xffab0000u)
CHECK (i32_23_v4si, v4si, unsigned int, 4, 0xffab0000u)
CHECK (i32_24_v2si, v2si, unsigned int, 2, 0xfffffffdu)
CHECK (i32_25_v4si, v4si, unsigned int, 4, 0xfffffffdu)
CHECK (i32_26_v2si, v2si, unsigned int, 2, 0xfffeu)
CHECK (i32_27_v4si, v4si, unsigned int, 4, 0xfffeu)
CHECK (i16_28_v4hi, v4hi, unsigned short, 4, 0xab)
CHECK (i16_29_v8hi, v8hi, unsigned short, 8, 0xab)
CHECK (i16_30_v4hi, v4hi, unsigned short, 4, 0xab00)
CHECK (i16_31_v8hi, v8hi, unsigned short, 8, 0xab00)
CHECK (i16_32_v4hi, v4hi, unsigned short, 4, 0xffab)
CHECK (i16_33_v8hi, v8hi, unsigned short, 8, 0xffab)
CHECK (i16_34_v4hi, v4hi, unsigned short, 4, 0xabff)
CHECK (i16_35_v8hi, v8hi, unsigned short, 8, 0xabff)
CHECK (i16_36_v4hi, v4hi, unsigned short, 4, 0xfffd)
CHECK (i16_37_v8hi, v8hi, unsigned short, 8, 0xfffd)
CHECK (i16_38_v4hi, v4hi, unsigned short, 4, 0x8000)
CHECK (i16_39_v8hi, v8hi, unsigned short, 8, 0x8000)
CHECK (i8_40_v8qi, v8qi, unsigned char, 8, 0xab)
CHECK (i8_41_v16qi, v16qi, unsigned char, 16, 0xab)
CHECK (i8_42_v8qi, v8qi, unsigned char, 8, 0xfd)
CHECK (i8_43_v16qi, v16qi, unsigned char, 16, 0xfd)
CHECK (i8_44_v8qi, v8qi, unsigned char, 8, 0x0)
CHECK (i8_45_v16qi, v16qi, unsigned char, 16, 0x0)
CHECK (i8_46_v8qi, v8qi, unsigned char, 8, 0xff)
CHECK (i8_47_v16qi, v16qi, unsigned char, 16, 0xff)
CHECK (f32_48_v2sf, v2sf, float, 2, 1.5f)
CHECK (f32_49_v4sf, v4sf, float, 4, 1.5f)
CHECK (f32_50_v2sf, v2sf, float, 2, 0.0f)
CHECK (f32_51_v4sf, v4sf, float, 4, 0.0f)
CHECK (f32_52_v2sf, v2sf, float, 2, -2.0f)
CHECK (f32_53_v4sf, v4sf, float, 4, -2.0f)
CHECK (f32_54_v2sf, v2sf, float, 2, 0.5f)
CHECK (f32_55_v4sf, v4sf, float, 4, 0.5f)

/* Elements of 64 bits with every byte 0 or 255.  */
__attribute__ ((noinline)) static v2di i64_a (v2di x)
{
  return x + (v2di) { 0xff00ff00ff00ff00ULL, 0xff00ff00ff00ff00ULL };
}

__attribute__ ((noinline)) static v2di i64_b (v2di x)
{
  return x + (v2di) { 0x00ffff00ffff00ffULL, 0x00ffff00ffff00ffULL };
}

static void check_i64 (void)
{
  volatile v2di zero = { 0, 0 };
  volatile v2di a = i64_a (zero), b = i64_b (zero);
  if (a[0] != 0xff00ff00ff00ff00ULL || a[1] != 0xff00ff00ff00ff00ULL
      || b[0] != 0x00ffff00ffff00ffULL || b[1] != 0x00ffff00ffff00ffULL)
    errors++;
}

int main (void)
{

  check_i32_0_v2si ();
  check_i32_1_v4si ();
  check_i32_2_v2si ();
  check_i32_3_v4si ();
  check_i32_4_v2si ();
  check_i32_5_v4si ();
  check_i32_6_v2si ();
  check_i32_7_v4si ();
  check_i32_8_v2si ();
  check_i32_9_v4si ();
  check_i32_10_v2si ();
  check_i32_11_v4si ();
  check_i32_12_v2si ();
  check_i32_13_v4si ();
  check_i32_14_v2si ();
  check_i32_15_v4si ();
  check_i32_16_v2si ();
  check_i32_17_v4si ();
  check_i32_18_v2si ();
  check_i32_19_v4si ();
  check_i32_20_v2si ();
  check_i32_21_v4si ();
  check_i32_22_v2si ();
  check_i32_23_v4si ();
  check_i32_24_v2si ();
  check_i32_25_v4si ();
  check_i32_26_v2si ();
  check_i32_27_v4si ();
  check_i16_28_v4hi ();
  check_i16_29_v8hi ();
  check_i16_30_v4hi ();
  check_i16_31_v8hi ();
  check_i16_32_v4hi ();
  check_i16_33_v8hi ();
  check_i16_34_v4hi ();
  check_i16_35_v8hi ();
  check_i16_36_v4hi ();
  check_i16_37_v8hi ();
  check_i16_38_v4hi ();
  check_i16_39_v8hi ();
  check_i8_40_v8qi ();
  check_i8_41_v16qi ();
  check_i8_42_v8qi ();
  check_i8_43_v16qi ();
  check_i8_44_v8qi ();
  check_i8_45_v16qi ();
  check_i8_46_v8qi ();
  check_i8_47_v16qi ();
  check_f32_48_v2sf ();
  check_f32_49_v4sf ();
  check_f32_50_v2sf ();
  check_f32_51_v4sf ();
  check_f32_52_v2sf ();
  check_f32_53_v4sf ();
  check_f32_54_v2sf ();
  check_f32_55_v4sf ();
  check_i64 ();
  if (errors)
    abort ();
  return 0;
}
