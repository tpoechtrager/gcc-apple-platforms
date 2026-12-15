
/* What libSystem gives libunwind on Darwin: the unwind sections of the image that holds an
   address. A static program is one image (else the loader tells the images, dyld-images.c). The linker defines the section$start and
   section$end symbols. */
#include <stdbool.h>
#include <stdint.h>

struct dyld_unwind_sections {
  const void* mh;
  const void* dwarf_section;
  uintptr_t dwarf_section_length;
  const void* compact_unwind_section;
  uintptr_t compact_unwind_section_length;
};

extern char eh_start[] __asm("section$start$__TEXT$__eh_frame");
extern char eh_end[] __asm("section$end$__TEXT$__eh_frame");
extern char mh_header[] __asm("__mh_execute_header");

bool emu_find_unwind_sections(void* addr, struct dyld_unwind_sections* info);

bool _dyld_find_unwind_sections(void* addr, struct dyld_unwind_sections* info) {
  /* A dyld-linked program: the loader has written its images (dyld-images.c). */
  if (emu_find_unwind_sections(addr, info))
    return true;
  (void)addr;
  info->mh = mh_header;
  info->dwarf_section = eh_start;
  info->dwarf_section_length = eh_end - eh_start;
  info->compact_unwind_section = 0;
  info->compact_unwind_section_length = 0;
  return true;
}
