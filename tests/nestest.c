#include "nes/cpu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned char ram[2048], prg[16384];
} test_machine;
static uint8_t read_byte(void *context, uint16_t address) {
    test_machine *m = context;
    if (address < 0x2000)
        return m->ram[address & 0x7ff];
    if (address >= 0x8000)
        return m->prg[address & 0x3fff];
    return 0;
}
static void write_byte(void *context, uint16_t address, uint8_t value) {
    test_machine *m = context;
    if (address < 0x2000)
        m->ram[address & 0x7ff] = value;
}
int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s nestest.nes nestest.log\n", argv[0]);
        return 2;
    }
    FILE *rom = fopen(argv[1], "rb"), *log = fopen(argv[2], "r");
    if (!rom || !log) {
        perror("opening nestest files");
        return 2;
    }
    test_machine m = {0};
    unsigned char header[16];
    if (fread(header, 1, 16, rom) != 16 || memcmp(header, "NES\x1a", 4) != 0 || header[4] != 1 ||
        fread(m.prg, 1, sizeof(m.prg), rom) != sizeof(m.prg)) {
        fprintf(stderr, "Unsupported nestest ROM\n");
        return 2;
    }
    fclose(rom);
    nes_cpu c;
    nes_cpu_init(&c, (nes_cpu_bus){&m, read_byte, write_byte});
    for (int i = 0; i < 7; i++)
        nes_cpu_tick(&c);
    c.pc = 0xc000;
    char line[256];
    unsigned count = 0;
    while (fgets(line, sizeof(line), log)) {
        unsigned pc, a, x, y, p, sp;
        unsigned long long cyc;
        char *regs = strstr(line, "A:"), *cycles = strstr(line, "CYC:");
        if (!regs || !cycles || sscanf(line, "%x", &pc) != 1 ||
            sscanf(regs, "A:%x X:%x Y:%x P:%x SP:%x", &a, &x, &y, &p, &sp) != 5 ||
            sscanf(cycles, "CYC:%llu", &cyc) != 1) {
            fprintf(stderr, "Bad log line %u\n", count + 1);
            return 2;
        }
        if (c.pc != pc || c.a != a || c.x != x || c.y != y || c.status != p || c.sp != sp ||
            c.cycles != cyc) {
            fprintf(stderr,
                    "Mismatch at line %u: expected %sactual PC:%04X A:%02X X:%02X Y:%02X P:%02X "
                    "SP:%02X CYC:%llu\n",
                    count + 1, line, c.pc, c.a, c.x, c.y, c.status, c.sp,
                    (unsigned long long)c.cycles);
            return 1;
        }
        count++;
        do {
            if (nes_cpu_tick(&c) != NES_CPU_RUNNING) {
                fprintf(stderr, "CPU halted at line %u\n", count);
                return 1;
            }
        } while (c.step != 0);
    }
    fclose(log);
    printf("Matched %u nestest trace entries\n", count);
    return count ? 0 : 2;
}
