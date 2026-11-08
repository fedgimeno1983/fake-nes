#include "nes/cpu.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t memory[65536];
    uint16_t addresses[64];
    unsigned count;
    bool writes[64];
} test_bus;

static uint8_t read_byte(void *context, uint16_t address) {
    test_bus *bus = context;
    bus->addresses[bus->count] = address;
    bus->writes[bus->count++] = false;
    return bus->memory[address];
}

static void write_byte(void *context, uint16_t address, uint8_t value) {
    test_bus *bus = context;
    bus->addresses[bus->count] = address;
    bus->writes[bus->count++] = true;
    bus->memory[address] = value;
}

static void test_indexed_and_rmw(void) {
    test_bus bus = {0};
    nes_cpu cpu;
    nes_cpu_init(&cpu, (nes_cpu_bus){&bus, read_byte, write_byte});
    cpu.resetting = false;
    cpu.pc = 0x8000;
    cpu.x = 1;
    bus.memory[0x8000] = 0xbd; /* LDA $12ff,X */
    bus.memory[0x8001] = 0xff;
    bus.memory[0x8002] = 0x12;
    bus.memory[0x1300] = 0x81;
    bus.memory[0x8003] = 0x06; /* ASL $10 */
    bus.memory[0x8004] = 0x10;
    bus.memory[0x10] = 0x81;
    for (int i = 0; i < 10; i++)
        assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
    const uint16_t addresses[] = {0x8000, 0x8001, 0x8002, 0x1200, 0x1300,
                                  0x8003, 0x8004, 0x10,   0x10,   0x10};
    assert(memcmp(bus.addresses, addresses, sizeof(addresses)) == 0);
    assert(cpu.a == 0x81 && bus.memory[0x10] == 2 && (cpu.status & 1));
    assert(bus.writes[8] && bus.writes[9]);
}

static void test_irq_and_nmi(void) {
    test_bus bus = {0};
    nes_cpu cpu;
    nes_cpu_init(&cpu, (nes_cpu_bus){&bus, read_byte, write_byte});
    cpu.resetting = false;
    cpu.pc = 0x8000;
    cpu.sp = 0xfd;
    bus.memory[0x8000] = 0x58; /* CLI */
    bus.memory[0x8001] = 0xea; /* NOP: IRQ is delayed after CLI */
    bus.memory[0xfffe] = 0x34;
    bus.memory[0xffff] = 0x12;
    nes_cpu_set_irq(&cpu, true);
    for (int i = 0; i < 11; i++)
        assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
    assert(cpu.pc == 0x1234 && cpu.sp == 0xfa);
    assert(bus.memory[0x1fd] == 0x80 && bus.memory[0x1fc] == 0x02);
    assert((bus.memory[0x1fb] & 0x10) == 0);
    assert(bus.addresses[4] == 0x8002 && bus.addresses[5] == 0x8002);
    assert(bus.addresses[9] == 0xfffe && bus.addresses[10] == 0xffff);

    bus.count = 0;
    bus.memory[0xfffa] = 0x78;
    bus.memory[0xfffb] = 0x56;
    bus.memory[0x1234] = 0xea; /* Interrupt entry does not poll for another interrupt. */
    nes_cpu_set_nmi(&cpu, true);
    for (int i = 0; i < 9; i++)
        assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
    assert(cpu.pc == 0x5678 && bus.addresses[7] == 0xfffa && bus.addresses[8] == 0xfffb);
}

static void test_nmi_vector_hijack(void) {
    for (int brk = 0; brk < 2; brk++) {
        for (int late = 0; late < 2; late++) {
            test_bus bus = {0};
            nes_cpu cpu;
            nes_cpu_init(&cpu, (nes_cpu_bus){&bus, read_byte, write_byte});
            cpu.resetting = false;
            cpu.pc = 0x8000;
            cpu.sp = 0xfd;
            bus.memory[0x8000] = brk ? 0x00 : 0xea;
            bus.memory[0xfffa] = 0x78;
            bus.memory[0xfffb] = 0x56;
            bus.memory[0xfffe] = 0x34;
            bus.memory[0xffff] = 0x12;
            if (!brk)
                cpu.irq_pending = true;
            /* The vector uses the NMI level sampled through cycle four. */
            for (int i = 0; i < 3 + late; i++)
                assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
            nes_cpu_set_nmi(&cpu, true);
            for (int i = 0; i < 4 - late; i++)
                assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
            assert(cpu.pc == (late ? 0x1234 : 0x5678));
            assert(bus.addresses[5] == (late ? 0xfffe : 0xfffa));
            assert(bus.addresses[6] == (late ? 0xffff : 0xfffb));
            assert((bus.memory[0x1fb] & 0x10) == (brk ? 0x10 : 0));
            assert(bus.memory[0x1fc] == (brk ? 2 : 0));
            assert(cpu.nmi_pending == (bool)late);
        }
    }
}

static void test_interrupt_polling(void) {
    /* A pulse during the opcode cycle is retained even if IRQ falls on the final cycle. */
    test_bus bus = {0};
    nes_cpu cpu;
    nes_cpu_init(&cpu, (nes_cpu_bus){&bus, read_byte, write_byte});
    cpu.resetting = false;
    cpu.pc = 0x8000;
    cpu.status = 0x20;
    bus.memory[0x8000] = 0xea;
    nes_cpu_set_irq(&cpu, true);
    nes_cpu_tick(&cpu);
    nes_cpu_set_irq(&cpu, false);
    nes_cpu_tick(&cpu);
    assert(cpu.irq_pending);
    nes_cpu_tick(&cpu);
    assert(cpu.interrupt_step == 2 && bus.addresses[2] == 0x8001);

    /* A late NMI on a taken branch waits for the following instruction. */
    memset(&bus, 0, sizeof(bus));
    nes_cpu_init(&cpu, (nes_cpu_bus){&bus, read_byte, write_byte});
    cpu.resetting = false;
    cpu.pc = 0x8000;
    bus.memory[0x8000] = 0xd0; /* BNE +0 */
    bus.memory[0x8001] = 0;
    bus.memory[0x8002] = 0xea;
    nes_cpu_tick(&cpu);
    nes_cpu_set_nmi(&cpu, true);
    nes_cpu_tick(&cpu);
    nes_cpu_tick(&cpu);
    assert(cpu.pc == 0x8002 && !cpu.nmi_polled);
    nes_cpu_tick(&cpu);
    nes_cpu_tick(&cpu);
    assert(cpu.nmi_polled && cpu.pc == 0x8003);
    nes_cpu_tick(&cpu);
    assert(cpu.interrupt_step == 2 && bus.addresses[5] == 0x8003);
}

int main(void) {
    test_indexed_and_rmw();
    test_irq_and_nmi();
    test_nmi_vector_hijack();
    test_interrupt_polling();
    test_bus bus = {0};
    nes_cpu cpu;
    bus.memory[0xfffc] = 0x00;
    bus.memory[0xfffd] = 0x80;
    bus.memory[0x8000] = 0xa9; /* LDA #$80 */
    bus.memory[0x8001] = 0x80;
    bus.memory[0x8002] = 0x8d; /* STA $1234 */
    bus.memory[0x8003] = 0x34;
    bus.memory[0x8004] = 0x12;
    bus.memory[0x8005] = 0xea;
    nes_cpu_init(&cpu, (nes_cpu_bus){&bus, read_byte, write_byte});
    for (int i = 0; i < 7; i++)
        assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
    assert(cpu.pc == 0x8000 && cpu.sp == 0xfd && cpu.cycles == 7);
    const uint16_t reset_addresses[] = {0, 0, 0x100, 0x1ff, 0x1fe, 0xfffc, 0xfffd};
    assert(memcmp(bus.addresses, reset_addresses, sizeof(reset_addresses)) == 0);
    for (int i = 0; i < 8; i++)
        assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
    assert(cpu.a == 0x80 && (cpu.status & 0x80));
    assert(bus.memory[0x1234] == 0x80 && bus.writes[12]);
    assert(cpu.pc == 0x8006 && cpu.cycles == 15 && bus.count == 15);
    bus.memory[0x8006] = 0x02; /* KIL */
    assert(nes_cpu_tick(&cpu) == NES_CPU_RUNNING);
    assert(nes_cpu_tick(&cpu) == NES_CPU_HALTED);
    puts("CPU scaffold tests passed");
    return 0;
}
