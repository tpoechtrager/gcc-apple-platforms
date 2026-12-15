int main(int argc, char **argv) { volatile int *p = 0; (void) argv; return *p + argc - 1; }
