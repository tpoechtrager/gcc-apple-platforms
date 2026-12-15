/* Linker script of the helpers: one segment (read, write, execute) at BASE (--defsym BASE=...), see build-helpers.sh.
 * __base and __end are the range of addresses from which the seccomp filter lets system calls through. */
ENTRY(_start)
PHDRS {
  image PT_LOAD FILEHDR PHDRS FLAGS(7);
}
SECTIONS
{
  . = BASE;
  __base = .;
  . += SIZEOF_HEADERS;
  .text : { *(.text .text.*) } :image
  .data : { *(.data .data.* .rodata .rodata.*) } :image
  .bss : { *(.bss .bss.* COMMON) } :image
  . = ALIGN(4096);
  __end = .;
  /DISCARD/ : { *(.comment) *(.ARM.attributes) *(.note*) *(.eh_frame*) *(.ARM.exidx*) }
}
