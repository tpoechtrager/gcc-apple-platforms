/* vm_allocate, vm_remap (a copy of a page that is executable) and vm_deallocate, used by the
   trampolines of libgcc. Pages are 4 KB on x86_64. Exit status 0 when everything works, 1 to 5 for
   the step that failed. */
typedef unsigned int port_t;
typedef unsigned long vmaddr;
int vm_allocate(port_t task, vmaddr *addr, vmaddr size, int flags);
int vm_deallocate(port_t task, vmaddr addr, vmaddr size);
int vm_remap(port_t task, vmaddr *target, vmaddr size, vmaddr mask, int flags, port_t src_task, vmaddr src,
             int copy, int *cur, int *max, int inherit);
extern port_t mach_task_self_;

/* A function of a page of its own: "mov $42, %eax; ret". */
__asm__ (".text\n.p2align 12\n.globl _page_src\n_page_src:\nmovl $42, %eax\nret\n.space 4088\n");
extern char page_src[];

int main(void)
{
  port_t t = mach_task_self_;
  vmaddr base = 0, target;
  int cur = 0, max = 0;
  int (*f)(void);
  if (vm_allocate(t, &base, 0x2000, 1) || !base || (base & 0xfff))
    return 1;
  ((int *) base)[0] = 7;
  target = base + 0x1000;
  vm_deallocate(t, target, 0x1000);
  if (vm_remap(t, &target, 0x1000, 0, 0, t, (vmaddr) page_src, 0, &cur, &max, 1) || target != base + 0x1000)
    return 2;
  if (!(cur & 4))
    return 3;
  f = (int (*)(void)) target;
  if (f() != 42)
    return 4;
  if (vm_deallocate(t, base, 0x2000))
    return 5;
  return 0;
}
