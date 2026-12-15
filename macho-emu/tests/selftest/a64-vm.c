/* vm_allocate, vm_remap (a copy of a page that is executable) and vm_deallocate, used by the
   trampolines of libgcc. Pages are 16 KB on arm64. Exit status 0 when everything works, 1 to 7 for
   the step that failed. */
typedef unsigned int port_t;
typedef unsigned long vmaddr;
int vm_allocate(port_t task, vmaddr *addr, vmaddr size, int flags);
int vm_deallocate(port_t task, vmaddr addr, vmaddr size);
int vm_remap(port_t task, vmaddr *target, vmaddr size, vmaddr mask, int flags, port_t src_task, vmaddr src,
             int copy, int *cur, int *max, int inherit);
extern port_t mach_task_self_;

/* Two instructions of a function: "mov w0, #42; ret", then one page of 16 KB. */
__asm__ (".text\n.p2align 14\n.globl _page_src\n_page_src:\nmov w0, #42\nret\n.space 16376\n");
extern char page_src[];

int main(void)
{
  port_t t = mach_task_self_;
  vmaddr base = 0, target;
  int cur = 0, max = 0;
  int (*f)(void);
  if (vm_allocate(t, &base, 0x8000, 1) || !base || (base & 0x3fff))
    return 1;
  ((int *) base)[0] = 7;                             /* the first page is writable */
  target = base + 0x4000;
  vm_deallocate(t, target, 0x4000);
  if (vm_remap(t, &target, 0x4000, 0, 0, t, (vmaddr) page_src, 0, &cur, &max, 1) || target != base + 0x4000)
    return 2;
  if (!(cur & 4))
    return 3;
  f = (int (*)(void)) target;
  if (f() != 42)
    return 4;
  if (vm_deallocate(t, base, 0x8000))
    return 5;
  return 0;
}
