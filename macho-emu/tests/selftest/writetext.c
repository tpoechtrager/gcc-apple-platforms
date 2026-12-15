int main(void) { *(volatile int *) (void *) main = 0; return 0; }
