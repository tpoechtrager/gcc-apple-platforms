
/* The images of the program, for _dyld_image_count and friends and for the unwinder. The loader writes
   one entry for each image (the program first, then its dylibs in load order, the C library image last)
   into emu_images; an entry without a mach header ends the list. */
#include <stdbool.h>
#include <stdint.h>

#define EMU_MAX_IMAGES 256
#define EMU_NAME 200

struct emu_image {
  uintptr_t mh, end, eh, eh_size, ui, ui_size, slide;
  char name[EMU_NAME];
};

struct emu_image emu_images[EMU_MAX_IMAGES + 1];

struct dyld_unwind_sections {
  const void* mh;
  const void* dwarf_section;
  uintptr_t dwarf_section_length;
  const void* compact_unwind_section;
  uintptr_t compact_unwind_section_length;
};

/* What libSystem gives libunwind on Darwin: the unwind sections of the image that holds ADDR. */
bool emu_find_unwind_sections(void* addr, struct dyld_unwind_sections* info) {
  for (int i = 0; i < EMU_MAX_IMAGES; i++) {
    struct emu_image* r = emu_images + i;

    if (r->mh && (uintptr_t)addr >= r->mh && (uintptr_t)addr < r->end) {
      info->mh = (const void*)r->mh;
      info->dwarf_section = (const void*)r->eh;
      info->dwarf_section_length = r->eh_size;
      info->compact_unwind_section = (const void*)r->ui;
      info->compact_unwind_section_length = r->ui_size;
      return true;
    }
  }

  return false;
}

uint32_t _dyld_image_count(void) {
  uint32_t n = 0;

  while (n < EMU_MAX_IMAGES && emu_images[n].mh)
    n++;
  return n;
}

const char* _dyld_get_image_name(uint32_t i) {
  return i < EMU_MAX_IMAGES && emu_images[i].mh ? emu_images[i].name : 0;
}

const void* _dyld_get_image_header(uint32_t i) {
  return i < EMU_MAX_IMAGES ? (const void*)emu_images[i].mh : 0;
}

intptr_t _dyld_get_image_vmaddr_slide(uint32_t i) {
  return i < EMU_MAX_IMAGES && emu_images[i].mh ? (intptr_t)emu_images[i].slide : 0;
}
