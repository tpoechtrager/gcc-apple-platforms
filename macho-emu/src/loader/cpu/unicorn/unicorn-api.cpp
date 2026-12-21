#include "unicorn-api.h"
#include <cstdlib>
#include <string>
#include "cpu/cpu.h"
#if UNICORN_DLOPEN
#include <dlfcn.h>
#endif

#if UNICORN_DLOPEN

namespace {

void* openLibrary(std::string& tried) {
  const char* env = getenv("EMU_UNICORN_LIB");

  if (env && *env) {
    void* h = dlopen(env, RTLD_NOW | RTLD_LOCAL);

    if (!h) {
      const char* err = dlerror();

      throw Fail(EXIT_BAD_IMAGE, std::string("cannot load EMU_UNICORN_LIB=") + env + ": " + (err ? err : "?"));
    }

    return h;
  }

#ifdef __APPLE__
  static const char* const names[] = {"libunicorn.2.dylib", "libunicorn.dylib"};
#else
  static const char* const names[] = {"libunicorn.so.2", "libunicorn.so"};
#endif

  for (const char* n : names) {
    if (void* h = dlopen(n, RTLD_NOW | RTLD_LOCAL)) {
      return h;
    }

    tried += std::string(tried.empty() ? "" : ", ") + n;
  }

  return nullptr;
}

template <class T>
void sym(void* lib, T& f, const char* name) {
  f = reinterpret_cast<T>(dlsym(lib, name));

  if (!f) {
    throw Fail(EXIT_BAD_IMAGE, std::string("libunicorn has no symbol ") + name + " (Unicorn 2.1 or newer is required)");
  }
}

} // namespace

const UcApi* loadUnicorn() {
  static UcApi api;
  static bool loaded = false;

  if (loaded) {
    return &api;
  }

  std::string tried;
  void* lib = openLibrary(tried);

  if (!lib) {
    throw Fail(EXIT_BAD_IMAGE, "Unicorn mode needs libunicorn (" + tried +
                                   "), which was not found. Install Unicorn 2.1 or newer, set EMU_UNICORN_LIB=<path to "
                                   "the library>, or use --native for the host architecture");
  }

  // uc_version returns (major << 24) | (minor << 16) | (patch << 8) | extra.
  auto version = reinterpret_cast<unsigned (*)(unsigned*, unsigned*)>(dlsym(lib, "uc_version"));
  unsigned major = version ? version(nullptr, nullptr) >> 24 : 0;

  if (major != UC_API_MAJOR) {
    throw Fail(EXIT_BAD_IMAGE, "libunicorn has major version " + std::to_string(major) + ", this loader needs " +
                                   std::to_string(UC_API_MAJOR));
  }

#define SYM(n) sym(lib, api.n, "uc_" #n)
  SYM(open);
  SYM(close);
  SYM(strerror);
  SYM(ctl);
  SYM(reg_read);
  SYM(reg_write);
  SYM(mem_read);
  SYM(mem_write);
  SYM(mem_map);
  SYM(mem_map_ptr);
  SYM(mem_unmap);
  SYM(mem_protect);
  SYM(emu_start);
  SYM(emu_stop);
  SYM(hook_add);
  SYM(context_alloc);
  SYM(context_save);
  SYM(context_restore);
  SYM(context_free);
#undef SYM
  loaded = true;
  return &api;
}

#else

const UcApi* loadUnicorn() {
  static const UcApi api = {
      uc_open,        uc_close,       uc_strerror,    uc_ctl,         uc_reg_read,       uc_reg_write,
      uc_mem_read,    uc_mem_write,   uc_mem_map,     uc_mem_map_ptr, uc_mem_unmap,      uc_mem_protect,
      uc_emu_start,   uc_emu_stop,    uc_hook_add,    uc_context_alloc, uc_context_save, uc_context_restore,
      uc_context_free};

  return &api;
}

#endif
