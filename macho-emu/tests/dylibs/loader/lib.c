/* The dylibs of the loader tests; the macros select what one of them defines. */
#ifdef FOO
int foo (void) { return FOO; }   /* libx (FOO=1) and liby (FOO=2); libx without FOO at run time */
#endif
#ifdef BAR
int bar (void) { return 3; }
#endif
#ifdef ARR
int arr[4] = { 1, 2, 3, 4 };
int *get_arr (void) { return arr; }
#endif
#ifdef ZFN
int zfn (void) { return 7; }
#endif
#ifdef COAL_WEAK
__attribute__ ((weak, noinline)) int coal (void) { return 1; }
int call_coal (void) { return coal (); }
#endif
#ifdef COAL_STRONG
int coal (void) { return 2; }
#endif
#ifdef CALLS_C
int c (void);
int a (void) { return c (); }
#endif
#ifdef DEF
int DEF (void) { return 1; }
#endif
#ifdef PMISSING
int pmissing (void) { return 1; }
#endif
