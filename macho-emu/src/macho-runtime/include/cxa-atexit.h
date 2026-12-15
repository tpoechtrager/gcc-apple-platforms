
/* One process, one destructor stack. LLVM registers more than 1024 objects. */
extern void* realloc(void*, size_t);

struct destructor {
  void (*f)(void*);
  void* arg;
};
static struct destructor* fns;
static size_t nfns, capacity;

static void run_all(void) {
  while (nfns) {
    struct destructor d = fns[--nfns];
    d.f(d.arg);
  }

  free(fns);
  fns = NULL;
  capacity = 0;
}

int __cxa_atexit(void (*f)(void*), void* arg, void* dso) {
  (void)dso;

  if (nfns == capacity) {
    size_t next = capacity ? capacity * 2 : 64;

    if (next < capacity || next > (size_t)-1 / sizeof *fns)
      return -1;
    struct destructor* p = realloc(fns, next * sizeof *fns);

    if (!p)
      return -1;
    if (!capacity && atexit(run_all)) {
      free(p);
      return -1;
    }

    fns = p;
    capacity = next;
  }

  fns[nfns++] = (struct destructor){f, arg};
  return 0;
}
