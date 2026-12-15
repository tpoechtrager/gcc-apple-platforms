/* Instructions of ARMv6K and VFPv2. */
static long long m __attribute__((aligned(8)));
int main(void){int a,b;long long v;
__asm__ volatile("1: ldrex %0,[%1]\n strex %1,%0,[%2]\n clrex":"=&r"(a),"=&r"(b):"r"(&m));
__asm__ volatile("ldrexd %0,%H0,[%1]\n clrex":"=&r"(v):"r"(__builtin_assume_aligned(&m,8)));
__asm__ volatile("mcr p15,0,%0,c7,c10,5\n rev %0,%0\n uxtb %0,%0\n ssat %0,#8,%0":"+r"(a));
return 0;}
