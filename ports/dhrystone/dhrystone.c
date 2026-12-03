#include "runtime.h"

#define main dhrystone_main
#include "dhrystone_main.c"
#undef main

int main(void)
{
  int errors = 0;

  dhrystone_main(0, 0);

  errors += Int_Glob != 5;
  errors += Bool_Glob != 1;
  errors += Ch_1_Glob != 'A';
  errors += Ch_2_Glob != 'B';
  errors += Arr_1_Glob[8] != 7;
  errors += Arr_2_Glob[8][7] != NUMBER_OF_RUNS + 10;
  errors += Ptr_Glob->Discr != 0;
  errors += Ptr_Glob->variant.var_1.Enum_Comp != 2;

  unsigned long long scaled = User_Time
    ? (unsigned long long)NUMBER_OF_RUNS * 1000000000ull / ((unsigned long long)User_Time * 1757ull)
    : 0;

  printf("\n");
  printf("Runs             : %d\n", NUMBER_OF_RUNS);
  printf("Cycles           : %ld\n", User_Time);
  printf("Cycles/run       : %ld\n", User_Time / NUMBER_OF_RUNS);
  printf("DMIPS/MHz        : %u.%03u\n", (unsigned)(scaled / 1000), (unsigned)(scaled % 1000));
  printf("Result           : %s\n", errors ? "FAIL" : "PASS");

  return errors ? 1 : 0;
}
