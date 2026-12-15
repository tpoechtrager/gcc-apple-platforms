/* An undefined instruction (ud2): the loader stops the program with status 111. */
int main(void) { __asm__ volatile("ud2"); return 0; }
