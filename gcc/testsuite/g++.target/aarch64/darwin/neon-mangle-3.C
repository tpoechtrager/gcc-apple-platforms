// Test that the scalar poly types are mangled as Clang does on Darwin, where
// arm_neon.h defines them as uint8_t, uint16_t, uint64_t and __uint128_t.
// uint64_t is unsigned long long on Darwin, also on arm64.
// { dg-do compile { target { aarch64*-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O1" }

#include <arm_neon.h>

void p1 (poly64_t) {}
void p2 (poly8_t, poly16_t, poly128_t) {}
void p3 (const poly64_t *) {}

// { dg-final { scan-assembler {\n__Z2p1y:} } }
// { dg-final { scan-assembler {\n__Z2p2hto:} } }
// { dg-final { scan-assembler {\n__Z2p3PKy:} } }
