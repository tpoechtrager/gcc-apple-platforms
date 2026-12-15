/* The exit code names the slice of a universal binary that runs. */
int main(void) {
#if defined(__x86_64__)
  return 64;
#elif defined(__aarch64__) && !defined(__LP64__)
  return 32;
#elif defined(__aarch64__)
  return 8;
#elif defined(__ARM_ARCH_7S__)
  return 11;
#else
  return 9;
#endif
}
