static int rec(int n) { volatile char buf[256]; buf[0] = (char) n; return rec(n + 1) + buf[0]; }
int main(void) { return rec(0); }
