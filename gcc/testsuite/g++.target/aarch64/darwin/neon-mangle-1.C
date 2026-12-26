// Test that Advanced SIMD vector types are mangled as Clang does on Darwin:
// like structs called __simd64_<element> and __simd128_<element>, not with
// the AAPCS64 names such as __Int8x8_t.  Functions that take such types must
// link with the objects of Clang.
// { dg-do compile { target { aarch64*-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O1" }

#include <arm_neon.h>

void f1 (int8x8_t) {}
void f2 (uint8x16_t) {}
void f3 (float32x4_t) {}
void f4 (poly8x8_t) {}
void f5 (int64x2_t) {}
void f6 (float16x4_t) {}
void f7 (bfloat16x8_t) {}
void f8 (float64x2_t) {}
void f9 (int32x2_t *) {}
void f10 (poly64x2_t) {}
void f11 (mfloat8x8_t) {}

// { dg-final { scan-assembler {\n__Z2f115__simd64_int8_t:} } }
// { dg-final { scan-assembler {\n__Z2f217__simd128_uint8_t:} } }
// { dg-final { scan-assembler {\n__Z2f319__simd128_float32_t:} } }
// { dg-final { scan-assembler {\n__Z2f416__simd64_poly8_t:} } }
// { dg-final { scan-assembler {\n__Z2f517__simd128_int64_t:} } }
// { dg-final { scan-assembler {\n__Z2f618__simd64_float16_t:} } }
// { dg-final { scan-assembler {\n__Z2f720__simd128_bfloat16_t:} } }
// { dg-final { scan-assembler {\n__Z2f819__simd128_float64_t:} } }
// { dg-final { scan-assembler {\n__Z2f9P16__simd64_int32_t:} } }
// { dg-final { scan-assembler {\n__Z3f1018__simd128_poly64_t:} } }
// { dg-final { scan-assembler {\n__Z3f1118__simd64_mfloat8_t:} } }
