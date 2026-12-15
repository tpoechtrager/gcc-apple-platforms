/* A dylib built by Clang with native thread-local variables (__thread_vars, __thread_data, __thread_bss). */
__thread int a = 7;
__thread int b;
__thread char buf[100] = "tls in a dylib";
int tlv_get(void) { return a + b; }
void tlv_set(int x) { b = x; a++; }
char *tlv_buf(void) { return buf; }
