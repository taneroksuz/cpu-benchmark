#include "runtime.h"

#ifndef ITERATIONS
#define ITERATIONS 10
#endif

#define EXPECTED 0x7D56FC00u
#define NODES    512
#define LAPS     4

typedef struct node {
  struct node *next;
  uint32_t value;
} node_t;

static node_t nodes[NODES];
static uint16_t order[NODES];

static void build(void)
{
  uint32_t seed = 0x0BADF00Du;
  for (int i = 0; i < NODES; i++)
    order[i] = (uint16_t)i;
  for (int i = NODES - 1; i > 0; i--) {
    int j = (int)(((lcg_next(&seed) >> 16) * (uint32_t)(i + 1)) >> 16);
    uint16_t t = order[i];
    order[i] = order[j];
    order[j] = t;
  }
  for (int i = 0; i < NODES; i++) {
    nodes[order[i]].next = &nodes[order[(i + 1) % NODES]];
    nodes[order[i]].value = lcg_next(&seed);
  }
}

__attribute__((noipa)) static uint32_t run(void)
{
  const node_t *n = &nodes[order[0]];
  uint32_t sum = 0;
  for (int i = 0; i < NODES * LAPS; i++) {
    sum = sum * 31u + n->value;
    n = n->next;
  }
  return sum;
}

int main(void)
{
  perf_t p;
  uint32_t errors = 0, result = 0;

  build();

  perf_start(&p);
  for (int i = 0; i < ITERATIONS; i++) {
    result = run();
    errors += result != EXPECTED;
  }
  perf_stop(&p);

  return report("pointer-chase", ITERATIONS, &p, result, EXPECTED, errors);
}
