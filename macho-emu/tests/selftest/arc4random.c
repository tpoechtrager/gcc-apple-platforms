extern unsigned arc4random(void);

int main(void) {
  // Clang takes one low nibble per hex digit in a temporary filename.
  // The old generator repeated those nibbles every 16 calls.
  unsigned digits[16];
  for (int i = 0; i < 16; ++i) {
    digits[i] = arc4random() & 15;
  }

  for (int i = 0; i < 16; ++i) {
    if ((arc4random() & 15) != digits[i]) {
      return 0;
    }
  }

  return 1;
}
