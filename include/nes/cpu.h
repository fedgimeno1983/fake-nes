#ifndef NES_CPU_H
#define NES_CPU_H

#include <stdbool.h>
#include <stdint.h>

typedef uint8_t (*nes_cpu_read_fn)(void *context, uint16_t address);
typedef void (*nes_cpu_write_fn)(void *context, uint16_t address, uint8_t value);

typedef struct {
    void *context;
    nes_cpu_read_fn read;
    nes_cpu_write_fn write;
} nes_cpu_bus;

typedef enum { NES_CPU_RUNNING, NES_CPU_HALTED } nes_cpu_result;

typedef struct {
    nes_cpu_bus bus;
    uint16_t pc;
    uint8_t a, x, y, sp, status;
    uint64_t cycles;

    /* Internal state for the current bus cycle. */
    uint8_t opcode, step, operand, data;
    uint16_t address, base;
    bool resetting, page_crossed;
    bool irq_line, nmi_line, nmi_pending, irq_pending;
    bool irq_sample, nmi_sample, nmi_polled, branch_irq, branch_nmi;
    uint8_t interrupt_step;
    uint16_t interrupt_vector;
    nes_cpu_result result;
} nes_cpu;

/* Both bus callbacks must remain valid for the lifetime of the CPU. */
void nes_cpu_init(nes_cpu *cpu, nes_cpu_bus bus);
void nes_cpu_reset(nes_cpu *cpu);
/* IRQ is level-sensitive; NMI is latched on a rising edge. Set lines before
   ticking the cycle on which the new level is present. */
void nes_cpu_set_irq(nes_cpu *cpu, bool asserted);
void nes_cpu_set_nmi(nes_cpu *cpu, bool asserted);
/* Advance by one CPU cycle; every running cycle performs one bus access. */
nes_cpu_result nes_cpu_tick(nes_cpu *cpu);

#endif
