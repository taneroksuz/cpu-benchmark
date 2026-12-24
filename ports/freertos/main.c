#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "runtime.h"

#define ITEMS        16
#define TASK_STACK   256

static StaticTask_t producer_tcb, consumer_tcb, idle_tcb;
static StackType_t producer_stack[TASK_STACK];
static StackType_t consumer_stack[TASK_STACK];
static StackType_t idle_stack[configMINIMAL_STACK_SIZE];

static StaticQueue_t queue_control;
static uint8_t queue_storage[4 * sizeof(uint32_t)];
static QueueHandle_t queue;

static volatile uint32_t switches;
static volatile uint32_t external_irqs;

void freertos_assert(const char *file, int line)
{
  printf("assert: %s:%d\n", file, line);
  exit(3);
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
  (void)task;
  printf("stack overflow: %s\n", name);
  exit(4);
}

void freertos_risc_v_application_interrupt_handler(void)
{
  volatile int32_t *claim = (volatile int32_t *)CLIC_CLAIM_ADDR;
  int32_t id = *claim;
  if (id < 0)
    return;
  (void)*(volatile uint32_t *)UART_DATA_ADDR;
  *claim = id;
  external_irqs++;
}

void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack,
                                   configSTACK_DEPTH_TYPE *size)
{
  *tcb = &idle_tcb;
  *stack = idle_stack;
  *size = configMINIMAL_STACK_SIZE;
}

static void producer(void *arg)
{
  (void)arg;
  for (uint32_t i = 1; i <= ITEMS; i++) {
    if ((i & 3) == 0)
      vTaskDelay(1);
    xQueueSend(queue, &i, portMAX_DELAY);
  }
  for (;;)
    vTaskDelay(portMAX_DELAY);
}

static void consumer(void *arg)
{
  (void)arg;
  uint32_t sum = 0, value;
  TickType_t start = xTaskGetTickCount();
  uint64_t cycles = read_cycles();

  for (int i = 0; i < ITEMS; i++) {
    xQueueReceive(queue, &value, portMAX_DELAY);
    sum += value;
    switches++;
  }

  cycles = read_cycles() - cycles;
  TickType_t ticks = xTaskGetTickCount() - start;
  int pass = sum == ITEMS * (ITEMS + 1) / 2 && ticks >= ITEMS / 4 && switches == ITEMS;

  printf("\n");
  printf("%-12s: %s\n", "kernel", "FreeRTOS " tskKERNEL_VERSION_NUMBER);
  printf("%-12s: %u\n", "messages", (unsigned)switches);
  printf("%-12s: %u\n", "sum", (unsigned)sum);
  printf("%-12s: %u\n", "ticks", (unsigned)ticks);
  printf("%-12s: %u\n", "external irq", (unsigned)external_irqs);
  printf("%-12s: %llu\n", "cycles", (unsigned long long)cycles);
  printf("%-12s: %s\n", "result", pass ? "PASS" : "FAIL");

  exit(pass ? 0 : 1);
}

int main(void)
{
  queue = xQueueCreateStatic(4, sizeof(uint32_t), queue_storage, &queue_control);
  xTaskCreateStatic(consumer, "cons", TASK_STACK, NULL, 2, consumer_stack, &consumer_tcb);
  xTaskCreateStatic(producer, "prod", TASK_STACK, NULL, 1, producer_stack, &producer_tcb);
  vTaskStartScheduler();
  printf("scheduler returned\n");
  return 2;
}
