/* The number of CPUs that the program sees (CPUS): 1, or with --native and real threads the CPUs that the loader may
   run on. Every interface must agree. */
#include <errno.h>
#include <mach/mach.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/sysctl.h>
#include <TargetConditionals.h>
#include <unistd.h>

static int fails;

static void check(const char *what, long got, long want)
{
  if (got != want) {
    printf("cpus: %s: %ld, expected %ld\n", what, got, want);
    fails++;
  }
}

int main(void)
{
  int want = atoi(getenv("CPUS"));
  static const char *const names[] = {
    "hw.ncpu", "hw.activecpu", "hw.availcpu", "hw.logicalcpu", "hw.logicalcpu_max", "hw.physicalcpu",
    "hw.physicalcpu_max", "hw.perflevel0.logicalcpu", "hw.perflevel0.physicalcpu",
  };

  check("sysconf(_SC_NPROCESSORS_ONLN)", sysconf(_SC_NPROCESSORS_ONLN), want);
  check("sysconf(_SC_NPROCESSORS_CONF)", sysconf(_SC_NPROCESSORS_CONF), want);
  for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++) {
    int v = -1;
    size_t len = sizeof v;
    if (sysctlbyname(names[i], &v, &len, 0, 0) || len != sizeof v)
      printf("cpus: sysctlbyname(%s) failed, errno %d\n", names[i], errno), fails++;
    else
      check(names[i], v, want);
  }

  int mib[2] = { CTL_HW, HW_NCPU }, v = -1;
  size_t len = sizeof v;
  if (sysctl(mib, 2, &v, &len, 0, 0))
    fails++;
  check("sysctl(HW_NCPU)", v, want);
  mib[1] = HW_AVAILCPU;
  v = -1;
  if (sysctl(mib, 2, &v, &len, 0, 0))
    fails++;
  check("sysctl(HW_AVAILCPU)", v, want);

  v = 0;
  len = 0;
  if (sysctlbyname("hw.ncpu", 0, &len, 0, 0) || len != sizeof v) { /* the size query */
    puts("cpus: size query failed");
    fails++;
  }

  if (sysctlbyname("hw.no_such_name", &v, &len, 0, 0) == 0 || errno != ENOENT) {
    puts("cpus: an unknown name does not fail with ENOENT");
    fails++;
  }

#if !TARGET_OS_WATCH /* the watchOS SDK marks host_info unavailable */
  host_basic_info_data_t info;
  mach_msg_type_number_t count = HOST_BASIC_INFO_COUNT;
  if (host_info(mach_host_self(), HOST_BASIC_INFO, (host_info_t) &info, &count) != KERN_SUCCESS) {
    puts("cpus: host_info failed");
    fails++;
  } else {
    check("host_info max_cpus", info.max_cpus, want);
    check("host_info avail_cpus", info.avail_cpus, want);
    check("host_info logical_cpu", info.logical_cpu, want);
    check("host_info physical_cpu", info.physical_cpu, want);
  }

#endif

  if (!fails)
    printf("cpus: %d ok\n", want);
  return fails != 0;
}
