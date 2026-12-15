#include "alignment.h"

// The natural alignment of an arm64 exclusive or ordered access (LDXR, STXR, LDAXR, STLXR, LDXP,
// STXP, LDAR, STLR), which the hardware checks: 16 for a pair of 64 bit registers. 0 for other
// instructions, and for CAS and CASP (atomics that the check leaves out).
int needsAlignment64(uint32_t insn) {
  if (((insn >> 24) & 0x3f) != 0x08) {
    return 0;
  }

  if (((insn >> 23) & 1) && ((insn >> 21) & 1)) {
    return 0;
  }

  if ((insn >> 21) & 1) {
    return ((insn >> 30) & 1) ? 16 : 8;
  }

  return 1 << ((insn >> 30) & 3);
}

// Alignment hint of vld1 and vst1 with one to four registers (multiple elements): the base register
// Rn has to be aligned to BYTES. Returns the byte count or 0.
static int vldnHint(int typ, int align) {
  if ((typ == 0x7 || typ == 0xA || typ == 0x6 || typ == 0x2) && align) {
    if (align == 1) {
      return 8;
    }

    return align == 2 ? 16 : 32;
  }

  return 0;
}

// ARM32: the alignment in bytes of the memory access of the instruction at BYTES if
// the hardware faults on a smaller one: 4 for ldrd, strd, ldm, stm, push, pop, vldm, vstm, 8 for
// ldrexd and strexd. 0 for other instructions. For a vld1/vst1 alignment hint HINT is set (bytes)
// and RN is the base register.
int needsAlignment32(const uint8_t* b, bool thumb, int& hint, int& rn) {
  hint = 0;
  auto h = [&](int hn, int typ, int al, int r) {
    hint = vldnHint(typ, al);
    rn = r;
    (void)hn;
    return 0;
  };

  if (thumb) {
    uint32_t hw1 = b[0] | b[1] << 8;

    if ((hw1 & 0xFF90) == 0xF900) {
      uint32_t hw2 = b[2] | b[3] << 8;
      return h(0, (hw2 >> 8) & 15, (hw2 >> 4) & 3, hw1 & 15);
    }

    if ((hw1 & 0xF000) == 0xC000 || (hw1 & 0xFE00) == 0xB400 || (hw1 & 0xFE00) == 0xBC00) {
      return 4;
    }

    if ((hw1 & 0xF800) < 0xE800) {
      return 0;
    }

    uint32_t hw2 = b[2] | b[3] << 8;
    if ((hw1 & 0xFFF0) == 0xE8D0 && (hw2 & 0xF0) == 0x70) {
      return 8; // ldrexd
    }

    if ((hw1 & 0xFFF0) == 0xE8C0 && (hw2 & 0xF0) == 0x70) {
      return 8; // strexd
    }

    if ((hw1 & 0xFE40) == 0xE800 && (((hw1 >> 7) & 3) == 1 || ((hw1 >> 7) & 3) == 2)) {
      return 4; // ldm, stm
    }

    if ((hw1 & 0xFE40) == 0xE840 && (((hw1 >> 8) & 1) | ((hw1 >> 5) & 1))) {
      return 4; // ldrd, strd
    }

    if ((hw1 & 0xFE00) == 0xEC00 && (hw2 & 0xE00) == 0xA00) {
      int p = (hw1 >> 8) & 1, w = (hw1 >> 5) & 1;
      return (p == 1 && w == 0) ? 0 : 4; // vldm, vstm; not vldr, vstr
    }

    return 0;
  }

  uint32_t insn = b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24;
  if ((insn & 0xFF900000) == 0xF4000000) {
    return h(0, (insn >> 8) & 15, (insn >> 4) & 3, (insn >> 16) & 15);
  }

  if (insn >> 28 == 0xF) {
    return 0;
  }

  if ((insn & 0x0FF00FFF) == 0x01B00F9F || (insn & 0x0FF00FF0) == 0x01A00F90) {
    return 8; // ldrexd, strexd
  }

  uint32_t top = (insn >> 25) & 7;
  if (top == 4) {
    return 4; // ldm, stm, push, pop
  }

  if (top == 0 && ((insn & 0xF0) == 0xD0 || (insn & 0xF0) == 0xF0) && !(insn & 0x100000)) {
    return 4; // ldrd, strd
  }

  if (top == 6 && ((insn >> 8) & 0xE) == 0xA) {
    int p = (insn >> 24) & 1, w = (insn >> 21) & 1;
    return (p == 1 && w == 0) ? 0 : 4;
  }

  return 0;
}
