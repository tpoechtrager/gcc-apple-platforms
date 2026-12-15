#include "loader.h"

enum class RebaseOpcode : uint8_t {
  Done = 0x00,
  SetType = 0x10,
  SetSegmentOffset = 0x20,
  AddAddress = 0x30,
  AddScaled = 0x40,
  RebaseImmediate = 0x50,
  RebaseUleb = 0x60,
  RebaseAddAddress = 0x70,
  RebaseSkipping = 0x80,
};

void DynLoader::rebase(Image* img, uint64_t off, uint64_t size) {
  const Bytes& d = img->d;
  uint64_t i = off, end = off + size, w = img->w, segi = 0, a = 0;
  uint64_t mask = img->w == 8 ? ~0ull : 0xffffffffull;
  int typ = PointerFixup;
  auto rebasePointer = [&]() {
    if (typ != PointerFixup) {
      throw Fail(EXIT_BAD_IMAGE, fmt("%s: unsupported rebase type %d", img->path.c_str(), typ));
    }

    uint64_t p = segAddr(img, segi, a, (int)w);
    wr(img, p, (rd(img, p, (int)w) + img->slide) & mask, (int)w);
  };

  while (i < end) {
    uint8_t b = get<uint8_t>(d, i++);
    const auto op = static_cast<RebaseOpcode>(b & 0xf0);
    const int imm = b & 0x0f;

    if (op == RebaseOpcode::Done) {
      break;
    }

    switch (op) {
      case RebaseOpcode::SetType:
        typ = imm;
        break;

      case RebaseOpcode::SetSegmentOffset:
        segi = imm;
        a = uleb(d, i);
        break;

      case RebaseOpcode::AddAddress:
        a += uleb(d, i);
        break;

      case RebaseOpcode::AddScaled:
        a += imm * w;
        break;

      case RebaseOpcode::RebaseImmediate:
        for (int k = 0; k < imm; k++) {
          rebasePointer();
          a += w;
        }

        break;
      case RebaseOpcode::RebaseUleb: {
        uint64_t n = uleb(d, i);

        for (uint64_t k = 0; k < n; k++) {
          rebasePointer();
          a += w;
        }

        break;
      }

      case RebaseOpcode::RebaseAddAddress: {
        rebasePointer();
        a += w + uleb(d, i);
        break;
      }

      case RebaseOpcode::RebaseSkipping: {
        uint64_t n = uleb(d, i), skip = uleb(d, i);

        for (uint64_t k = 0; k < n; k++) {
          rebasePointer();
          a += w + skip;
        }

        break;
      }

      default:
        throw Fail(EXIT_BAD_IMAGE, fmt("%s: unknown rebase opcode 0x%x", img->path.c_str(), b));
    }
  }
}
