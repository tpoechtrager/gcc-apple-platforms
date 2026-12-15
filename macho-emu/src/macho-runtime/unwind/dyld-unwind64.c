
/* What libSystem gives libunwind on Darwin: the unwind sections of the image that holds an address.
   The loader writes them into emu_images (dyld-images.c). */
#include <stdbool.h>

struct dyld_unwind_sections;
bool emu_find_unwind_sections(void* addr, struct dyld_unwind_sections* info);

bool _dyld_find_unwind_sections(void* addr, struct dyld_unwind_sections* info) {
  return emu_find_unwind_sections(addr, info);
}
