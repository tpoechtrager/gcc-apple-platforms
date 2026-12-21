// opendir, readdir, readdir_r, rewinddir, telldir, seekdir, fdopendir and closedir on a directory with known entries
// (files, a directory with a nested directory, a symbolic link): the names, d_type, d_namlen and the errors. The exit
// code is the number of the first failed check.
#include <dirent.h>
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

extern DIR* fdopendir(int); // not declared by the iOS 4.2 SDK

static int n;
#define CHECK(c)    \
  do {              \
    n++;            \
    if (!(c))       \
      return n;     \
  } while (0)

struct seen {
  char name[64];
  int type, namlen;
};

static int list(DIR* d, struct seen* out, int max) {
  int count = 0;
  struct dirent* e;

  while ((e = readdir(d)) && count < max) {
    snprintf(out[count].name, sizeof out[count].name, "%s", e->d_name);
    out[count].type = e->d_type;
    out[count].namlen = e->d_namlen;
    count++;
  }

  return count;
}

static const struct seen* find(const struct seen* s, int count, const char* name) {
  for (int i = 0; i < count; i++)
    if (!strcmp(s[i].name, name))
      return &s[i];
  return 0;
}

static int touch(const char* dir, const char* name) {
  char path[256];
  snprintf(path, sizeof path, "%s/%s", dir, name);
  int fd = open(path, O_WRONLY | O_CREAT, 0644);

  if (fd < 0)
    return -1;
  return close(fd);
}

int main(void) {
  char top[64];
  char path[256], sub[256], nested[256], link[256];
  struct seen e[32];
  snprintf(top, sizeof top, "/tmp/emu-readdir-%d", (int)getpid());
  CHECK(mkdir(top, 0755) == 0);
  snprintf(sub, sizeof sub, "%s/sub", top);
  snprintf(nested, sizeof nested, "%s/sub/nested", top);
  snprintf(link, sizeof link, "%s/link", top);
  CHECK(mkdir(sub, 0755) == 0 && mkdir(nested, 0755) == 0);
  CHECK(touch(top, "alpha") == 0 && touch(top, "a-longer-file-name.txt") == 0 && touch(sub, "inner") == 0);
  CHECK(symlink("alpha", link) == 0);
  char target[64];
  ssize_t tn = readlink(link, target, sizeof target);
  CHECK(tn == 5 && !memcmp(target, "alpha", 5));

  DIR* d = opendir(top);
  CHECK(d);
  int count = list(d, e, 32);
  CHECK(count == 6); // . .. alpha a-longer-file-name.txt sub link
  CHECK(find(e, count, ".") && find(e, count, "..")->type == DT_DIR);
  CHECK(find(e, count, "alpha") && find(e, count, "alpha")->type == DT_REG && find(e, count, "alpha")->namlen == 5);
  CHECK(find(e, count, "a-longer-file-name.txt") && find(e, count, "a-longer-file-name.txt")->namlen == 22);
  CHECK(find(e, count, "sub") && find(e, count, "sub")->type == DT_DIR);
  CHECK(find(e, count, "link") && find(e, count, "link")->type == DT_LNK);
  CHECK(readdir(d) == 0);

  rewinddir(d); // the list again
  struct seen again[32];
  CHECK(list(d, again, 32) == count && !strcmp(again[0].name, e[0].name) && !strcmp(again[count - 1].name, e[count - 1].name));

  rewinddir(d); // telldir and seekdir
  readdir(d);
  readdir(d);
  long pos = telldir(d);
  struct dirent* third = readdir(d);
  CHECK(third && !strcmp(third->d_name, e[2].name));
  seekdir(d, pos);
  third = readdir(d);
  CHECK(third && !strcmp(third->d_name, e[2].name));

  rewinddir(d); // readdir_r
  struct dirent ent, *res = 0;
  CHECK(readdir_r(d, &ent, &res) == 0 && res == &ent && !strcmp(ent.d_name, e[0].name));
  CHECK(dirfd(d) >= 0);
  CHECK(closedir(d) == 0);

  d = opendir(nested); // an empty directory, one level down
  CHECK(d);
  count = list(d, e, 32);
  CHECK(count == 2);
  closedir(d);
  d = opendir(sub);
  CHECK(d);
  count = list(d, e, 32);
  CHECK(count == 4 && find(e, count, "nested")->type == DT_DIR && find(e, count, "inner")->type == DT_REG);
  closedir(d);

  int fd = open(sub, O_RDONLY); // fdopendir takes the descriptor over
  d = fdopendir(fd);
  CHECK(d && dirfd(d) == fd && list(d, e, 32) == 4);
  closedir(d);

  CHECK(opendir("/no/such/directory") == 0 && errno == ENOENT);
  snprintf(path, sizeof path, "%s/alpha", top);
  CHECK(opendir(path) == 0 && errno == ENOTDIR);

  unlink(link);
  unlink(path);
  snprintf(path, sizeof path, "%s/a-longer-file-name.txt", top);
  unlink(path);
  snprintf(path, sizeof path, "%s/inner", sub);
  unlink(path);
  rmdir(nested);
  rmdir(sub);
  rmdir(top);
  return 0;
}
