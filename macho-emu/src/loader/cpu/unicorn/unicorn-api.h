#pragma once
#include <unicorn/unicorn.h>

// The Unicorn functions the loader calls. The table is filled by dlsym when libunicorn is loaded at the
// first use (UNICORN_DLOPEN=1), or from the linked symbols otherwise, so that --native never loads it.
struct UcApi {
  uc_err (*open)(uc_arch, uc_mode, uc_engine**);
  uc_err (*close)(uc_engine*);
  const char* (*strerror)(uc_err);
  uc_err (*ctl)(uc_engine*, uc_control_type, ...);
  uc_err (*reg_read)(uc_engine*, int, void*);
  uc_err (*reg_write)(uc_engine*, int, const void*);
  uc_err (*mem_read)(uc_engine*, uint64_t, void*, size_t);
  uc_err (*mem_write)(uc_engine*, uint64_t, const void*, size_t);
  uc_err (*mem_map)(uc_engine*, uint64_t, uint64_t, uint32_t);
  uc_err (*mem_map_ptr)(uc_engine*, uint64_t, uint64_t, uint32_t, void*);
  uc_err (*mem_unmap)(uc_engine*, uint64_t, uint64_t);
  uc_err (*mem_protect)(uc_engine*, uint64_t, uint64_t, uint32_t);
  uc_err (*emu_start)(uc_engine*, uint64_t, uint64_t, uint64_t, size_t);
  uc_err (*emu_stop)(uc_engine*);
  uc_err (*hook_add)(uc_engine*, uc_hook*, int, void*, void*, uint64_t, uint64_t, ...);
  uc_err (*context_alloc)(uc_engine*, uc_context**);
  uc_err (*context_save)(uc_engine*, uc_context*);
  uc_err (*context_restore)(uc_engine*, uc_context*);
  uc_err (*context_free)(uc_context*);
};

// Loads libunicorn if needed and returns the table. Throws Fail when the library is missing or has the
// wrong major version.
const UcApi* loadUnicorn();
