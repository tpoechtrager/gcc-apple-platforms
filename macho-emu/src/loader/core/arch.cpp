#include "core/arch.h"

// The ARM subtype selects a slice in a universal binary. AArch64 models
// also run arm64_32 binaries, whose ABI is determined by the image.
const CpuModel* findCpuModel(const std::string& name) {
  static const CpuModel models[] = {
      {"1176", ARCH_ARM32, ARM_V6}, {"a8", ARCH_ARM32, ARM_V7},  {"a9", ARCH_ARM32, ARM_V7},
      {"a15", ARCH_ARM32, ARM_V7S}, {"a7", ARCH_ARM32, ARM_V7K}, {"max", ARCH_ARM64},
      {"a72", ARCH_ARM64},          {"a57", ARCH_ARM64},         {"a53", ARCH_ARM64},
      {"haswell", ARCH_X86_64},     {"skylake", ARCH_X86_64},    {"nehalem", ARCH_X86_64},
      {"qemu64", ARCH_X86_64},
  };

  for (const auto& model : models) {
    if (model.name == name) {
      return &model;
    }
  }

  return nullptr;
}
