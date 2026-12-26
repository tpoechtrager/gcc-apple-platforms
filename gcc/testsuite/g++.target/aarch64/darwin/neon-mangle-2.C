// Test that cv-qualified Advanced SIMD vector types are mangled as Clang
// does on Darwin, with the qualifiers before the name __simd64_<element> or
// __simd128_<element>, and that the substitutions refer to these names.
// { dg-do compile { target { aarch64*-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O1" }

#include <arm_neon.h>

void g1 (const int8x8_t *) {}
void g2 (const int8x8_t &) {}
void g3 (volatile float32x4_t *) {}
void g4 (const volatile uint16x8_t *) {}
void g5 (const int8x8_t *, int8x8_t, const int8x8_t *) {}
void g6 (int8x8_t, const int8x8_t &) {}
void g7 (const poly64x2_t *) {}
void g8 (const mfloat8x16_t &) {}

// { dg-final { scan-assembler {\n__Z2g1PK15__simd64_int8_t:} } }
// { dg-final { scan-assembler {\n__Z2g2RK15__simd64_int8_t:} } }
// { dg-final { scan-assembler {\n__Z2g3PV19__simd128_float32_t:} } }
// { dg-final { scan-assembler {\n__Z2g4PVK18__simd128_uint16_t:} } }
// { dg-final { scan-assembler {\n__Z2g5PK15__simd64_int8_tS_S1_:} } }
// { dg-final { scan-assembler {\n__Z2g615__simd64_int8_tRKS_:} } }
// { dg-final { scan-assembler {\n__Z2g7PK18__simd128_poly64_t:} } }
// { dg-final { scan-assembler {\n__Z2g8RK19__simd128_mfloat8_t:} } }
