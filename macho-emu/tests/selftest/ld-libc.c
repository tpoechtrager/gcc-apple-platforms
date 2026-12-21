// The libSystem functions that Xcode's ld imports (libc/libsystem-os.c, libc/corecrypto.c, malloc_size of libc.c):
// SHA-1 and SHA-256 through ccdigest and CCDigest, string and path functions, mkdtemp, mkpath_np, UUIDs, locks and
// the _simple_ string buffers.
// Exit code 0 when all checks pass, else the number of the first failed check.
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <libgen.h>
#if __has_include(<mach/vm_page_size.h>)
#include <mach/vm_page_size.h>
#else
#include <mach/mach_init.h> /* the iOS 4.2 SDK (armv6) declares vm_page_size here */
#endif
#include <malloc/malloc.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <uuid/uuid.h>

struct ccdigest_info {
  size_t output_size, state_size, block_size, oid_size;
  const unsigned char* oid;
  const void* initial_state;
  void (*compress)(void*, size_t, const void*);
  void (*final)(const struct ccdigest_info*, void*, unsigned char*);
};
extern const struct ccdigest_info* ccsha256_di(void);
extern const struct ccdigest_info* ccsha1_di(void);
extern void ccdigest_init(const struct ccdigest_info*, void*);
extern void ccdigest_update(const struct ccdigest_info*, void*, size_t, const void*);
extern int CCDigest(int, const void*, size_t, unsigned char*);
extern int asprintf(char**, const char*, ...);
extern char* dirname_r(const char*, char*);
extern int mkpath_np(const char*, mode_t);
extern void arc4random_buf(void*, size_t);
extern void os_unfair_lock_lock(volatile int*);
extern void os_unfair_lock_unlock(volatile int*);
extern _Bool os_unfair_lock_trylock(volatile int*);
extern void uuid_unparse_upper(const unsigned char*, char*);
extern void* _simple_salloc(void);
extern void _simple_sfree(void*);
extern char* _simple_string(void*);
extern int _simple_sresize(void*);
extern int _simple_sprintf(void*, const char*, ...);
extern int _simple_vsprintf(void*, const char*, va_list);
extern int _simple_sappend(void*, const char*);
extern int _simple_dprintf(int, const char*, ...);
extern void _simple_put(void*, int);
extern void _simple_putline(void*, int);
extern char* _simple_getenv(const char* const*, const char*);

static int check_no;
#define CHECK(c)          \
  do {                    \
    check_no++;           \
    if (!(c))             \
      return check_no;    \
  } while (0)

static void hex(const unsigned char* d, size_t n, char* out) {
  for (size_t i = 0; i < n; i++)
    sprintf(out + 2 * i, "%02x", d[i]);
}

// The digest of data in n pieces of the given size (the context is the one that corecrypto lays out).
static void digest(const struct ccdigest_info* di, const void* data, size_t len, size_t piece, char* out) {
  uint64_t ctx[64];
  unsigned char d[64];

  ccdigest_init(di, ctx);
  for (size_t i = 0; i < len; i += piece)
    ccdigest_update(di, ctx, len - i < piece ? len - i : piece, (const char*)data + i);
  di->final(di, ctx, d);
  hex(d, di->output_size, out);
}

int main(void) {
  char h[130];
  static char big[1000000];

  // SHA-256 and SHA-1 test vectors: "", "abc", the two block message, a million 'a'.
  digest(ccsha256_di(), "", 0, 1, h);
  CHECK(!strcmp(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
  digest(ccsha256_di(), "abc", 3, 3, h);
  CHECK(!strcmp(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
  const char* two = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  digest(ccsha256_di(), two, strlen(two), strlen(two), h);
  CHECK(!strcmp(h, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
  digest(ccsha256_di(), two, strlen(two), 7, h); // pieces that do not fill a block
  CHECK(!strcmp(h, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
  memset(big, 'a', sizeof big);
  digest(ccsha256_di(), big, sizeof big, 1000, h);
  CHECK(!strcmp(h, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
  digest(ccsha256_di(), big, sizeof big, 63, h);
  CHECK(!strcmp(h, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
  digest(ccsha1_di(), "abc", 3, 1, h);
  CHECK(!strcmp(h, "a9993e364706816aba3e25717850c26c9cd0d89d"));
  digest(ccsha1_di(), two, strlen(two), 64, h);
  CHECK(!strcmp(h, "84983e441c3bd26ebaae4aa1f95129e5e54670f1"));
  digest(ccsha1_di(), big, sizeof big, 4096, h);
  CHECK(!strcmp(h, "34aa973cd4c4daa4f61eeb2bdbad27316534016f"));
  // Messages around the block size, where the padding needs one block or two (hashes of that many 'a').
  static const struct {
    size_t n;
    int sha1;
    const char* want;
  } edge[] = {
      {55, 0, "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318"},
      {55, 1, "c1c8bbdc22796e28c0e15163d20899b65621d65a"},
      {56, 0, "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a"},
      {56, 1, "c2db330f6083854c99d4b5bfb6e8f29f201be699"},
      {63, 0, "7d3e74a05d7db15bce4ad9ec0658ea98e3f06eeecf16b4c6fff2da457ddc2f34"},
      {63, 1, "03f09f5b158a7a8cdad920bddc29b81c18a551f5"},
      {64, 0, "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb"},
      {64, 1, "0098ba824b5c16427bd7a1122a5a442a25ec644d"},
      {65, 0, "635361c48bb9eab14198e76ea8ab7f1a41685d6ad62aa9146d301d4f17eb0ae0"},
      {65, 1, "11655326c708d70319be2610e8a57d9a5b959d3b"},
      {119, 0, "31eba51c313a5c08226adf18d4a359cfdfd8d2e816b13f4af952f7ea6584dcfb"},
      {119, 1, "ee971065aaa017e0632a8ca6c77bb3bf8b1dfc56"},
      {120, 0, "2f3d335432c70b580af0e8e1b3674a7c020d683aa5f73aaaedfdc55af904c21c"},
      {120, 1, "f34c1488385346a55709ba056ddd08280dd4c6d6"},
  };
  for (size_t i = 0; i < sizeof edge / sizeof edge[0]; i++) {
    digest(edge[i].sha1 ? ccsha1_di() : ccsha256_di(), big, edge[i].n, edge[i].n, h);
    CHECK(!strcmp(h, edge[i].want));
    digest(edge[i].sha1 ? ccsha1_di() : ccsha256_di(), big, edge[i].n, 5, h);
    CHECK(!strcmp(h, edge[i].want));
  }
  unsigned char out[32];
  CHECK(CCDigest(10, "abc", 3, out) == 0);
  hex(out, 32, h);
  CHECK(!strcmp(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
  CHECK(CCDigest(8, "abc", 3, out) == 0);
  hex(out, 20, h);
  CHECK(!strcmp(h, "a9993e364706816aba3e25717850c26c9cd0d89d"));
  CHECK(CCDigest(99, "abc", 3, out) != 0);
  CHECK(ccsha256_di()->output_size == 32 && ccsha256_di()->block_size == 64 && ccsha256_di()->state_size == 32);

  // strings
  char buf[] = " a,b;;c ";
  char* save;
  char* t = strtok_r(buf, " ,;", &save);
  CHECK(t && !strcmp(t, "a"));
  t = strtok_r(0, " ,;", &save);
  CHECK(t && !strcmp(t, "b"));
  t = strtok_r(0, " ,;", &save);
  CHECK(t && !strcmp(t, "c") && !strtok_r(0, " ,;", &save));
  char buf2[] = "x y";
  CHECK(!strcmp(strtok(buf2, " "), "x") && !strcmp(strtok(0, " "), "y") && !strtok(0, " "));
  char* s;
  CHECK(asprintf(&s, "%s-%d-%05.1f", "ab", 42, 3.14159) == 11 && !strcmp(s, "ab-42-003.1"));
  free(s);

  // path names
  char p1[] = "/usr/lib/libc.dylib", p2[] = "dir/", p3[] = "///", p4[] = "name", p5[] = "";
  CHECK(!strcmp(basename(p1), "libc.dylib") && !strcmp(basename(p2), "dir") && !strcmp(basename(p3), "/"));
  CHECK(!strcmp(basename(p4), "name") && !strcmp(basename(p5), "."));
  char d[1024];
  CHECK(!strcmp(dirname_r("/usr/lib/libc.dylib", d), "/usr/lib"));
  CHECK(!strcmp(dirname_r("/usr/lib/", d), "/usr"));
  CHECK(!strcmp(dirname_r("name", d), ".") && !strcmp(dirname_r("/name", d), "/") && !strcmp(dirname_r("/", d), "/"));
  CHECK(!strcmp(dirname_r("a//b", d), "a") && !strcmp(dirname_r("", d), "."));

  // files
  char tmpl[] = "/tmp/ld-libc-XXXXXX";
  CHECK(mkdtemp(tmpl) == tmpl);
  struct stat st;
  CHECK(stat(tmpl, &st) == 0 && S_ISDIR(st.st_mode) && strcmp(tmpl + 13, "XXXXXX"));
  char deep[256];
  snprintf(deep, sizeof deep, "%s/a/b/c", tmpl);
  CHECK(mkpath_np(deep, 0755) == 0 && stat(deep, &st) == 0 && S_ISDIR(st.st_mode));
  CHECK(mkpath_np(deep, 0755) == 0);
  char file[300];
  snprintf(file, sizeof file, "%s/file", tmpl);
  close(open(file, O_RDWR | O_CREAT, 0600));
  snprintf(deep, sizeof deep, "%s/file/x", tmpl);
  CHECK(mkpath_np(deep, 0755) == ENOTDIR);
  unlink(file);
  snprintf(deep, sizeof deep, "%s/a/b/c", tmpl);
  rmdir(deep);
  snprintf(deep, sizeof deep, "%s/a/b", tmpl);
  rmdir(deep);
  snprintf(deep, sizeof deep, "%s/a", tmpl);
  rmdir(deep);
  CHECK(rmdir(tmpl) == 0);
  char bad[] = "/tmp/ld-libc-XXXX";
  CHECK(mkdtemp(bad) == 0 && errno == EINVAL);

  // UUIDs, random bytes, malloc, page size
  uuid_t u;
  uuid_clear(u);
  CHECK(uuid_is_null(u));
  uuid_generate_random(u);
  CHECK((u[6] >> 4) == 4 && (u[8] >> 6) == 2 && !uuid_is_null(u));
  char us[37];
  uuid_unparse_upper(u, us);
  CHECK(strlen(us) == 36 && us[8] == '-');
  unsigned char r1[64] = {0}, r2[64] = {0};
  arc4random_buf(r1, sizeof r1);
  arc4random_buf(r2, sizeof r2);
  CHECK(memcmp(r1, r2, sizeof r1) != 0);
  void* m = malloc(100);
  CHECK(malloc_size(m) >= 100 && malloc_size(m) < 200);
  void* m2 = malloc(100000);
  CHECK(malloc_size(m2) >= 100000);
  CHECK(malloc_good_size(100) >= 100 && malloc_good_size(1) >= 1);
  free(m);
  free(m2);
  CHECK(vm_page_size == (vm_size_t)getpagesize() && vm_page_mask == vm_page_size - 1 &&
        ((vm_size_t)1 << vm_page_shift) == vm_page_size);

  // _simple_*: a buffer that grows, appends after what the caller wrote into it, and goes to a file descriptor
  void* sb = _simple_salloc();
  CHECK(sb && !strcmp(_simple_string(sb), ""));
  CHECK(_simple_sprintf(sb, "%s=%d", "n", 42) == 0 && !strcmp(_simple_string(sb), "n=42"));
  CHECK(_simple_sappend(sb, ";x") == 0 && !strcmp(_simple_string(sb), "n=42;x"));
  for (int i = 0; i < 100; i++)
    CHECK(_simple_sprintf(sb, " item %03d", i) == 0);
  CHECK(strlen(_simple_string(sb)) == 6 + 100 * 9 && !strncmp(_simple_string(sb) + 6 + 99 * 9, " item 099", 9));
  _simple_string(sb)[3] = 0;
  CHECK(_simple_sresize(sb) == 0 && _simple_sprintf(sb, "%s", "!") == 0 && !strcmp(_simple_string(sb), "n=4!"));
  int pfd[2];
  CHECK(pipe(pfd) == 0);
  _simple_putline(sb, pfd[1]);
  CHECK(_simple_dprintf(pfd[1], "[%s:%x]", "d", 255) == 0);
  close(pfd[1]);
  char rd[64] = {0};
  CHECK(read(pfd[0], rd, sizeof rd - 1) == 11 && !strcmp(rd, "n=4!\n[d:ff]"));
  close(pfd[0]);
  _simple_sfree(sb);
  const char* const env[] = {"AB=1", "A=2", "ABC=3", 0};
  CHECK(!strcmp(_simple_getenv(env, "A"), "2") && !strcmp(_simple_getenv(env, "ABC"), "3") && !_simple_getenv(env, "B"));

  // os_unfair_lock
  volatile int lock = 0;
  os_unfair_lock_lock(&lock);
  CHECK(!os_unfair_lock_trylock(&lock));
  os_unfair_lock_unlock(&lock);
  CHECK(os_unfair_lock_trylock(&lock));
  os_unfair_lock_unlock(&lock);
  os_unfair_lock_lock(&lock);
  os_unfair_lock_unlock(&lock);
  return 0;
}
