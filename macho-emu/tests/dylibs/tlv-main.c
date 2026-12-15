#include <stdio.h>
int tlv_get(void);
void tlv_set(int);
char *tlv_buf(void);
extern __thread int a;
__thread int c = 3;
int main(void) {
  tlv_set(5);
  c += a;
  printf("%d %d %d %s\n", tlv_get(), a, c, tlv_buf());
  return 0;
}
