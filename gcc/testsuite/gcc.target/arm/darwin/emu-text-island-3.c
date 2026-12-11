/* 30 MB of code in three functions, so that there are places for islands.  */
void pad1 (void) { __asm__ volatile (".space 10000000"); }
void pad2 (void) { __asm__ volatile (".space 10000000"); }
void pad3 (void) { __asm__ volatile (".space 10000000"); }
