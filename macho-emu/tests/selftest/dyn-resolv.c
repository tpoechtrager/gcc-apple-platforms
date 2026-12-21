// A program that imports libresolv (/usr/lib/libresolv.9.dylib, built into the runtime directory).
extern int res_9_ninit(void *);
extern int res_9_getservers(void *, void *, int);
extern void res_9_ndestroy(void *);

int main(void) {
  char state[1024] = {0};
  if (res_9_ninit(state) != -1)
    return 1;
  if (res_9_getservers(state, 0, 0) != 0)
    return 2;
  res_9_ndestroy(state);
  return 0;
}
