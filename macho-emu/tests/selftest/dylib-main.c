int lib_val(void);
int lib_call(int, int, int);
int lib_len(int);
int main(void) { return lib_call(0, lib_val(), 2) == 42 && lib_len(0) == 5 && lib_len(1) == 5 ? 0 : 1; }
