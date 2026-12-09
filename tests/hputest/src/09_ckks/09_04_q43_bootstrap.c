/* Nexus-AM target for the full, streamed Q43 graph. The debugger supplies
 * the fixed data and receives the HPU's actual DDR writes at each stop. */
#include <hpu/irq.h>
#include <workload.h>

enum { Q43_LIMIT = 120000, Q43_GUARD = 64, Q43_COMMANDS = 8192 };
struct command {
  uint32_t word, line, count;
};
const uint64_t q43_ddr_base __attribute__((used)) = MEM_BASE;
struct command q43_commands[Q43_COMMANDS] __attribute__((aligned(64)));
/* control: operation (tile=1, finish=2), window lines, command count, result */
volatile uint32_t q43_control[16] __attribute__((aligned(64)));

__attribute__((noinline, used)) void q43_exchange(void) {
  __asm__ volatile("nop" ::: "memory");
}

static void cache_range(uintptr_t a, size_t bytes, int invalidate) {
  for (uintptr_t end = a + bytes; a < end; a += 64) {
    if (invalidate)
      __asm__ volatile(".insn i 0x0f, 2, x0, %0, 0" ::"r"(a) : "memory");
    else
      __asm__ volatile(".insn i 0x0f, 2, x0, %0, 2" ::"r"(a) : "memory");
  }
  mem_fence();
}

static int execute(uint32_t used, uint32_t n) {
  if (!used || used > Q43_LIMIT - Q43_GUARD || !n || n > Q43_COMMANDS)
    return 1;
  cache_range((uintptr_t)q43_commands, n * sizeof(struct command), 1);
  cache_range(MEM_BASE, (used + Q43_GUARD) * LINE_BYTES, 1);
  csr_write(CSR_FAULT, FAULT_VALID);
  if (clear_completion())
    return 1;
  csr_write(CSR_BASE_LO, (uint32_t)MEM_BASE);
  csr_write(CSR_BASE_HI, (uint32_t)(MEM_BASE >> 32));
  csr_write(CSR_SIZE_LO, used);
  csr_write(CSR_SIZE_HI, 0);
  if (expect_csr(CSR_BASE_LO, (uint32_t)MEM_BASE) ||
      expect_csr(CSR_BASE_HI, (uint32_t)(MEM_BASE >> 32)) ||
      expect_csr(CSR_SIZE_LO, used) || expect_csr(CSR_SIZE_HI, 0))
    return 1;
  csr_write(CSR_COMMIT, COMMIT);
  if (wait_window() || irq_reset_events())
    return 1;
  int rc = irq_open();
  if (!rc && (irq_event_count() || irq_handler_count()))
    rc = 1;
  for (uint32_t i = 0; !rc && i < n; ++i) {
    const struct command cmd = q43_commands[i];
    if ((cmd.word & 127) == 0x2b &&
        (!cmd.count || cmd.line >= used || cmd.count > used - cmd.line)) {
      rc = 1;
      break;
    }
    if (i + 1 == n && cmd.word != 0x7000005b) {
      rc = 1;
      break;
    }
    register uintptr_t line __asm__("x10") = cmd.line;
    register uintptr_t count __asm__("x11") = cmd.count;
#define Q43_WORD(w)                                                            \
  __asm__ volatile(".word " #w ::"r"(line), "r"(count) : "memory")
    switch (cmd.word) {
#include "issue.inc"
    default:
      rc = 1;
    }
#undef Q43_WORD
  }
  if (!rc)
    rc = wait_program();
  irq_close();
  if (!rc && (irq_event_count() != 1 || irq_handler_count() != 1 ||
              (csr_read(CSR_IRQ) & IRQ_LEVEL)))
    rc = 1;
  mem_fence();
  return rc;
}

int main(void) {
  __asm__ volatile("" ::"r"(&q43_ddr_base));
  q43_control[3] = 0;
  for (;;) {
    cache_range((uintptr_t)q43_control, sizeof(q43_control), 0);
    q43_exchange();
    cache_range((uintptr_t)q43_control, sizeof(q43_control), 1);
    if (q43_control[0] == 2)
      return q43_control[3] != 0;
    int result = q43_control[0] != 1 || execute(q43_control[1], q43_control[2]);
    q43_control[3] = result;
    if (result) {
      cache_range((uintptr_t)q43_control, sizeof(q43_control), 0);
      q43_exchange();
      return 1;
    }
  }
}
