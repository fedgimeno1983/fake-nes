#include "nes/cpu.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t memory[65536];
    struct { unsigned address, value, write; } cycles[16];
    unsigned count;
} machine;

static uint8_t read_byte(void *context, uint16_t address) {
    machine *m = context;
    if (m->count < 16) {
        m->cycles[m->count].address = address;
        m->cycles[m->count].value = m->memory[address];
        m->cycles[m->count].write = 0;
    }
    m->count++;
    return m->memory[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value) {
    machine *m = context;
    if (m->count < 16) {
        m->cycles[m->count].address = address;
        m->cycles[m->count].value = value;
        m->cycles[m->count].write = 1;
    }
    m->count++;
    m->memory[address] = value;
}

static int number(unsigned *value) { return scanf("%u", value) == 1; }

int main(void) {
    unsigned total, test;
    if (!number(&total)) return 2;
    for (test = 0; test < total; test++) {
        machine m = {0};
        nes_cpu cpu;
        unsigned pc, s, a, x, y, p, count, address, value, write;
        unsigned epc, es, ea, ex, ey, ep;
        if (scanf("%u%u%u%u%u%u%u", &pc, &s, &a, &x, &y, &p, &count) != 7)
            return 2;
        for (unsigned i = 0; i < count; i++) {
            if (scanf("%u%u", &address, &value) != 2 || address > 65535 || value > 255)
                return 2;
            m.memory[address] = (uint8_t)value;
        }
        if (scanf("%u%u%u%u%u%u%u", &epc, &es, &ea, &ex, &ey, &ep, &count) != 7)
            return 2;
        nes_cpu_init(&cpu, (nes_cpu_bus){&m, read_byte, write_byte});
        cpu.resetting = false;
        cpu.pc = pc; cpu.sp = s; cpu.a = a; cpu.x = x; cpu.y = y; cpu.status = p;
        for (unsigned i = 0; i < count; i++) nes_cpu_tick(&cpu);
        if (cpu.pc != epc || cpu.sp != es || cpu.a != ea || cpu.x != ex || cpu.y != ey ||
            cpu.status != ep || m.count != count || cpu.step != 0 || cpu.result != NES_CPU_RUNNING) {
            fprintf(stderr, "Test %u: CPU state or cycle count mismatch\n", test);
            return 1;
        }
        for (unsigned i = 0; i < count; i++) {
            if (scanf("%u%u%u", &address, &value, &write) != 3) return 2;
            if (i >= 16 || m.cycles[i].address != address || m.cycles[i].value != value ||
                m.cycles[i].write != write) {
                fprintf(stderr, "Test %u: bus cycle %u mismatch\n", test, i + 1);
                return 1;
            }
        }
        if (!number(&count)) return 2;
        for (unsigned i = 0; i < count; i++) {
            if (scanf("%u%u", &address, &value) != 2 || address > 65535) return 2;
            if (m.memory[address] != value) {
                fprintf(stderr, "Test %u: memory at %04x mismatch\n", test, address);
                return 1;
            }
        }
    }
    printf("Passed %u single-instruction tests\n", total);
    return 0;
}
