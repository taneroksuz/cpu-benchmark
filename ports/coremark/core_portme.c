#include <stddef.h>
#include "coremark.h"
#include "core_portme.h"

#if VALIDATION_RUN
volatile ee_s32 seed1_volatile = 0x3415;
volatile ee_s32 seed2_volatile = 0x3415;
volatile ee_s32 seed3_volatile = 0x66;
#endif
#if PERFORMANCE_RUN
volatile ee_s32 seed1_volatile = 0x0;
volatile ee_s32 seed2_volatile = 0x0;
volatile ee_s32 seed3_volatile = 0x66;
#endif
#if PROFILE_RUN
volatile ee_s32 seed1_volatile = 0x8;
volatile ee_s32 seed2_volatile = 0x8;
volatile ee_s32 seed3_volatile = 0x8;
#endif
volatile ee_s32 seed4_volatile = ITERATIONS;
volatile ee_s32 seed5_volatile = 0;

ee_u32 default_num_contexts = 1;

static uint64_t mtime_start, mtime_stop;
static uint64_t cycle_start, cycle_stop;
static uint64_t instret_start, instret_stop;

void start_time(void)
{
  mtime_start = read_mtime();
  instret_start = read_instret();
  cycle_start = read_cycles();
}

void stop_time(void)
{
  cycle_stop = read_cycles();
  instret_stop = read_instret();
  mtime_stop = read_mtime();
}

CORE_TICKS get_time(void)
{
  return (CORE_TICKS)(mtime_stop - mtime_start);
}

secs_ret time_in_secs(CORE_TICKS ticks)
{
  return (secs_ret)(ticks / RTC_FREQ_HZ);
}

void portable_init(core_portable *p, int *argc, char *argv[])
{
  (void)argc;
  (void)argv;
  if (sizeof(ee_ptr_int) != sizeof(ee_u8 *))
    ee_printf("ERROR! ee_ptr_int cannot hold a pointer\n");
  if (sizeof(ee_u32) != 4)
    ee_printf("ERROR! ee_u32 is not 32 bits wide\n");
  p->portable_id = 1;
}

void portable_fini(core_portable *p)
{
  core_results *r = (core_results *)((char *)p - offsetof(core_results, port));
  uint64_t cycles = cycle_stop - cycle_start;
  uint64_t instret = instret_stop - instret_start;
  uint64_t milli = cycles ? (uint64_t)r->iterations * 1000000000ull / cycles : 0;
  uint64_t cpi = instret ? cycles * 1000 / instret : 0;

  p->portable_id = 0;

  ee_printf("Cycles           : %llu\n", (unsigned long long)cycles);
  ee_printf("Instructions     : %llu\n", (unsigned long long)instret);
  ee_printf("CPI              : %u.%03u\n", (unsigned)(cpi / 1000), (unsigned)(cpi % 1000));
  ee_printf("CoreMark/MHz     : %u.%03u\n", (unsigned)(milli / 1000), (unsigned)(milli % 1000));

  if (r->err)
    exit(1);
}
