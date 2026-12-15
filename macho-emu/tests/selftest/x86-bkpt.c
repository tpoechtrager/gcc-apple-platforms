/* int3: a CPU exception that is neither undefined nor a memory fault, status 121. */
int main(void) { __asm__ volatile("int3"); return 0; }
