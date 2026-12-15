#include "core/machine.h"

// Lay out argc, argv, envp like the kernel does. sp is 4 but not 8 aligned on ARM. arm64 has 8 byte
// words and a 16 byte aligned sp, arm64_32 4 byte words and a 16 byte aligned sp.
uint64_t Machine::buildStack(const std::vector<std::string>& argv,
                             const std::vector<std::string>& envp) {
  Memory& m = mem();
  uint64_t top = STACK_TOP;
  m.mmapOrDie(top - g_stack_size, g_stack_size, MEM_R | MEM_W);
  uint64_t p = top - 16;

  auto putstr = [&](const std::string& s) {
    p -= s.size() + 1;
    m.mustWrite(p, s.c_str(), s.size() + 1);
    return p;
  };
  std::vector<uint64_t> ptrs, eptrs;

  for (auto& a : argv) {
    ptrs.push_back(putstr(a));
  }

  for (auto& e : envp) {
    eptrs.push_back(putstr(e));
  }

  uint64_t exe = putstr(argv[0]);
  std::vector<uint64_t> words = {argv.size()};
  words.insert(words.end(), ptrs.begin(), ptrs.end());
  words.push_back(0);
  words.insert(words.end(), eptrs.begin(), eptrs.end());
  words.push_back(0);
  words.push_back(exe);
  words.push_back(0);
  int w = ai->wide ? 8 : 4;
  uint64_t sp;

  if (ai->wide || ai->a64) {
    p &= ~15ull;
    sp = (p - (uint64_t)w * words.size()) & ~15ull;
  } else {
    p &= ~7ull;
    sp = p - 4 * words.size();

    if (sp % 8 == 0) {
      sp -= 4;
    }
  }

  Bytes b;

  for (uint64_t x : words) {
    pushWord(b, x, w);
  }

  m.mustWrite(sp, b.data(), b.size());
  return sp;
}
