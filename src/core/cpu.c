#include "nes/cpu.h"

#include <string.h>

enum { C = 1, Z = 2, I = 4, D = 8, B = 16, U = 32, V = 64, N = 128 };
typedef enum { IMP, ACC, IMM, ZP, ZPX, ZPY, ABS, ABX, ABY, INX, INY, REL, IND } mode;
typedef enum {
    ORA,
    AND,
    EOR,
    ADC,
    STA,
    LDA,
    CMP,
    SBC,
    ASL,
    ROL,
    LSR,
    ROR,
    STX,
    LDX,
    DEC,
    INC,
    BIT,
    JMP,
    JSR,
    RTS,
    RTI,
    BRK,
    PHP,
    PLP,
    PHA,
    PLA,
    STY,
    LDY,
    CPY,
    CPX,
    BPL,
    BMI,
    BVC,
    BVS,
    BCC,
    BCS,
    BNE,
    BEQ,
    CLC,
    SEC,
    CLI,
    SEI,
    CLV,
    CLD,
    SED,
    TAX,
    TXA,
    TAY,
    TYA,
    TSX,
    TXS,
    DEX,
    DEY,
    INX_OP,
    INY_OP,
    NOP,
    SLO,
    RLA,
    SRE,
    RRA,
    SAX,
    LAX,
    DCP,
    ISC,
    ANC,
    ALR,
    ARR,
    AXS,
    LAS,
    XAA,
    AHX,
    SHX,
    SHY,
    TAS,
    KIL
} operation;
typedef struct {
    operation op;
    mode mode;
} instruction;
#define X(op, mode)                                                                                \
    { op, mode }
static const instruction instructions[256] = {
    X(BRK, IMP), X(ORA, INX),    X(KIL, IMP), X(SLO, INX), X(NOP, ZP),     X(ORA, ZP),  X(ASL, ZP),
    X(SLO, ZP),  X(PHP, IMP),    X(ORA, IMM), X(ASL, ACC), X(ANC, IMM),    X(NOP, ABS), X(ORA, ABS),
    X(ASL, ABS), X(SLO, ABS),    X(BPL, REL), X(ORA, INY), X(KIL, IMP),    X(SLO, INY), X(NOP, ZPX),
    X(ORA, ZPX), X(ASL, ZPX),    X(SLO, ZPX), X(CLC, IMP), X(ORA, ABY),    X(NOP, IMP), X(SLO, ABY),
    X(NOP, ABX), X(ORA, ABX),    X(ASL, ABX), X(SLO, ABX), X(JSR, ABS),    X(AND, INX), X(KIL, IMP),
    X(RLA, INX), X(BIT, ZP),     X(AND, ZP),  X(ROL, ZP),  X(RLA, ZP),     X(PLP, IMP), X(AND, IMM),
    X(ROL, ACC), X(ANC, IMM),    X(BIT, ABS), X(AND, ABS), X(ROL, ABS),    X(RLA, ABS), X(BMI, REL),
    X(AND, INY), X(KIL, IMP),    X(RLA, INY), X(NOP, ZPX), X(AND, ZPX),    X(ROL, ZPX), X(RLA, ZPX),
    X(SEC, IMP), X(AND, ABY),    X(NOP, IMP), X(RLA, ABY), X(NOP, ABX),    X(AND, ABX), X(ROL, ABX),
    X(RLA, ABX), X(RTI, IMP),    X(EOR, INX), X(KIL, IMP), X(SRE, INX),    X(NOP, ZP),  X(EOR, ZP),
    X(LSR, ZP),  X(SRE, ZP),     X(PHA, IMP), X(EOR, IMM), X(LSR, ACC),    X(ALR, IMM), X(JMP, ABS),
    X(EOR, ABS), X(LSR, ABS),    X(SRE, ABS), X(BVC, REL), X(EOR, INY),    X(KIL, IMP), X(SRE, INY),
    X(NOP, ZPX), X(EOR, ZPX),    X(LSR, ZPX), X(SRE, ZPX), X(CLI, IMP),    X(EOR, ABY), X(NOP, IMP),
    X(SRE, ABY), X(NOP, ABX),    X(EOR, ABX), X(LSR, ABX), X(SRE, ABX),    X(RTS, IMP), X(ADC, INX),
    X(KIL, IMP), X(RRA, INX),    X(NOP, ZP),  X(ADC, ZP),  X(ROR, ZP),     X(RRA, ZP),  X(PLA, IMP),
    X(ADC, IMM), X(ROR, ACC),    X(ARR, IMM), X(JMP, IND), X(ADC, ABS),    X(ROR, ABS), X(RRA, ABS),
    X(BVS, REL), X(ADC, INY),    X(KIL, IMP), X(RRA, INY), X(NOP, ZPX),    X(ADC, ZPX), X(ROR, ZPX),
    X(RRA, ZPX), X(SEI, IMP),    X(ADC, ABY), X(NOP, IMP), X(RRA, ABY),    X(NOP, ABX), X(ADC, ABX),
    X(ROR, ABX), X(RRA, ABX),    X(NOP, IMM), X(STA, INX), X(NOP, IMM),    X(SAX, INX), X(STY, ZP),
    X(STA, ZP),  X(STX, ZP),     X(SAX, ZP),  X(DEY, IMP), X(NOP, IMM),    X(TXA, IMP), X(XAA, IMM),
    X(STY, ABS), X(STA, ABS),    X(STX, ABS), X(SAX, ABS), X(BCC, REL),    X(STA, INY), X(KIL, IMP),
    X(AHX, INY), X(STY, ZPX),    X(STA, ZPX), X(STX, ZPY), X(SAX, ZPY),    X(TYA, IMP), X(STA, ABY),
    X(TXS, IMP), X(TAS, ABY),    X(SHY, ABX), X(STA, ABX), X(SHX, ABY),    X(AHX, ABY), X(LDY, IMM),
    X(LDA, INX), X(LDX, IMM),    X(LAX, INX), X(LDY, ZP),  X(LDA, ZP),     X(LDX, ZP),  X(LAX, ZP),
    X(TAY, IMP), X(LDA, IMM),    X(TAX, IMP), X(LAX, IMM), X(LDY, ABS),    X(LDA, ABS), X(LDX, ABS),
    X(LAX, ABS), X(BCS, REL),    X(LDA, INY), X(KIL, IMP), X(LAX, INY),    X(LDY, ZPX), X(LDA, ZPX),
    X(LDX, ZPY), X(LAX, ZPY),    X(CLV, IMP), X(LDA, ABY), X(TSX, IMP),    X(LAS, ABY), X(LDY, ABX),
    X(LDA, ABX), X(LDX, ABY),    X(LAX, ABY), X(CPY, IMM), X(CMP, INX),    X(NOP, IMM), X(DCP, INX),
    X(CPY, ZP),  X(CMP, ZP),     X(DEC, ZP),  X(DCP, ZP),  X(INY_OP, IMP), X(CMP, IMM), X(DEX, IMP),
    X(AXS, IMM), X(CPY, ABS),    X(CMP, ABS), X(DEC, ABS), X(DCP, ABS),    X(BNE, REL), X(CMP, INY),
    X(KIL, IMP), X(DCP, INY),    X(NOP, ZPX), X(CMP, ZPX), X(DEC, ZPX),    X(DCP, ZPX), X(CLD, IMP),
    X(CMP, ABY), X(NOP, IMP),    X(DCP, ABY), X(NOP, ABX), X(CMP, ABX),    X(DEC, ABX), X(DCP, ABX),
    X(CPX, IMM), X(SBC, INX),    X(NOP, IMM), X(ISC, INX), X(CPX, ZP),     X(SBC, ZP),  X(INC, ZP),
    X(ISC, ZP),  X(INX_OP, IMP), X(SBC, IMM), X(NOP, IMP), X(SBC, IMM),    X(CPX, ABS), X(SBC, ABS),
    X(INC, ABS), X(ISC, ABS),    X(BEQ, REL), X(SBC, INY), X(KIL, IMP),    X(ISC, INY), X(NOP, ZPX),
    X(SBC, ZPX), X(INC, ZPX),    X(ISC, ZPX), X(SED, IMP), X(SBC, ABY),    X(NOP, IMP), X(ISC, ABY),
    X(NOP, ABX), X(SBC, ABX),    X(INC, ABX), X(ISC, ABX)};
#undef X
static uint8_t read_bus(nes_cpu *c, uint16_t a) { return c->bus.read(c->bus.context, a); }
static void write_bus(nes_cpu *c, uint16_t a, uint8_t v) { c->bus.write(c->bus.context, a, v); }
static void flag(nes_cpu *c, int f, bool b) {
    if (b)
        c->status |= f;
    else
        c->status &= (uint8_t)~f;
}
static void nz(nes_cpu *c, uint8_t v) {
    flag(c, Z, v == 0);
    flag(c, N, (v & 128) != 0);
}
static void compare(nes_cpu *c, uint8_t a, uint8_t b) {
    flag(c, C, a >= b);
    nz(c, (uint8_t)(a - b));
}
static void add(nes_cpu *c, uint8_t v) {
    uint16_t sum = (uint16_t)c->a + v + !!(c->status & C);
    flag(c, V, ((~(c->a ^ v) & (c->a ^ sum)) & 0x80) != 0);
    flag(c, C, sum > 255);
    c->a = (uint8_t)sum;
    nz(c, c->a);
}
static void read_op(nes_cpu *c, operation op, uint8_t v) {
    switch (op) {
    case ORA:
        c->a |= v;
        nz(c, c->a);
        break;
    case AND:
        c->a &= v;
        nz(c, c->a);
        break;
    case EOR:
        c->a ^= v;
        nz(c, c->a);
        break;
    case ADC:
        add(c, v);
        break;
    case SBC:
        add(c, (uint8_t)~v);
        break;
    case LDA:
        c->a = v;
        nz(c, v);
        break;
    case LDX:
        c->x = v;
        nz(c, v);
        break;
    case LDY:
        c->y = v;
        nz(c, v);
        break;
    case LAX:
        c->a = c->x = v;
        nz(c, v);
        break;
    case LAS:
        c->a = c->x = c->sp = (uint8_t)(v & c->sp);
        nz(c, c->a);
        break;
    case CMP:
        compare(c, c->a, v);
        break;
    case CPX:
        compare(c, c->x, v);
        break;
    case CPY:
        compare(c, c->y, v);
        break;
    case BIT:
        flag(c, Z, (c->a & v) == 0);
        flag(c, N, v & N);
        flag(c, V, v & V);
        break;
    case ANC:
        c->a &= v;
        nz(c, c->a);
        flag(c, C, c->a & N);
        break;
    case ALR:
        c->a &= v;
        flag(c, C, c->a & 1);
        c->a >>= 1;
        nz(c, c->a);
        break;
    case ARR:
        c->a &= v;
        c->a = (uint8_t)((c->a >> 1) | ((c->status & C) ? 128 : 0));
        nz(c, c->a);
        flag(c, C, c->a & 64);
        flag(c, V, ((c->a >> 6) ^ (c->a >> 5)) & 1);
        break;
    case AXS: {
        uint8_t t = (uint8_t)(c->a & c->x);
        flag(c, C, t >= v);
        c->x = (uint8_t)(t - v);
        nz(c, c->x);
        break;
    }
    case XAA:
        c->a = (uint8_t)(c->x & v);
        nz(c, c->a);
        break;
    default:
        break;
    }
}
static uint8_t modify(nes_cpu *c, operation op, uint8_t v) {
    bool carry = (c->status & C) != 0;
    switch (op) {
    case ASL:
    case SLO:
        flag(c, C, v & 128);
        v <<= 1;
        break;
    case LSR:
    case SRE:
        flag(c, C, v & 1);
        v >>= 1;
        break;
    case ROL:
    case RLA:
        flag(c, C, v & 128);
        v = (uint8_t)((v << 1) | carry);
        break;
    case ROR:
    case RRA:
        flag(c, C, v & 1);
        v = (uint8_t)((v >> 1) | (carry ? 128 : 0));
        break;
    case DEC:
    case DCP:
        v--;
        break;
    case INC:
    case ISC:
        v++;
        break;
    default:
        break;
    }
    switch (op) {
    case SLO:
        read_op(c, ORA, v);
        break;
    case SRE:
        read_op(c, EOR, v);
        break;
    case RLA:
        read_op(c, AND, v);
        break;
    case RRA:
        read_op(c, ADC, v);
        break;
    case DCP:
        read_op(c, CMP, v);
        break;
    case ISC:
        read_op(c, SBC, v);
        break;
    default:
        nz(c, v);
        break;
    }
    return v;
}
static bool is_write(operation op) {
    return op == STA || op == STX || op == STY || op == SAX || op == AHX || op == SHX ||
           op == SHY || op == TAS;
}
static bool is_rmw(operation op) {
    return op == ASL || op == LSR || op == ROL || op == ROR || op == DEC || op == INC ||
           op == SLO || op == SRE || op == RLA || op == RRA || op == DCP || op == ISC;
}
static uint8_t write_value(nes_cpu *c, operation op) {
    uint8_t high = (uint8_t)((c->base >> 8) + 1);
    switch (op) {
    case STA:
        return c->a;
    case STX:
        return c->x;
    case STY:
        return c->y;
    case SAX:
        return c->a & c->x;
    case TAS:
        c->sp = c->a & c->x;
        return c->sp & high;
    case AHX:
        return c->a & c->x & high;
    case SHX:
        return c->x & high;
    case SHY:
        return c->y & high;
    default:
        return 0;
    }
}
static void implied(nes_cpu *c, operation op) {
    switch (op) {
    case CLC:
        c->status &= (uint8_t)~C;
        break;
    case SEC:
        c->status |= C;
        break;
    case CLI:
        c->status &= (uint8_t)~I;
        break;
    case SEI:
        c->status |= I;
        break;
    case CLV:
        c->status &= (uint8_t)~V;
        break;
    case CLD:
        c->status &= (uint8_t)~D;
        break;
    case SED:
        c->status |= D;
        break;
    case TAX:
        c->x = c->a;
        nz(c, c->x);
        break;
    case TAY:
        c->y = c->a;
        nz(c, c->y);
        break;
    case TXA:
        c->a = c->x;
        nz(c, c->a);
        break;
    case TYA:
        c->a = c->y;
        nz(c, c->a);
        break;
    case TSX:
        c->x = c->sp;
        nz(c, c->x);
        break;
    case TXS:
        c->sp = c->x;
        break;
    case DEX:
        c->x--;
        nz(c, c->x);
        break;
    case DEY:
        c->y--;
        nz(c, c->y);
        break;
    case INX_OP:
        c->x++;
        nz(c, c->x);
        break;
    case INY_OP:
        c->y++;
        nz(c, c->y);
        break;
    default:
        break;
    }
}
void nes_cpu_init(nes_cpu *c, nes_cpu_bus bus) {
    memset(c, 0, sizeof(*c));
    c->bus = bus;
    c->status = I | U;
    nes_cpu_reset(c);
}
void nes_cpu_reset(nes_cpu *c) {
    c->resetting = true;
    c->step = 0;
    c->interrupt_step = 0;
    c->irq_pending = false;
    c->nmi_pending = false;
    c->irq_sample = c->nmi_sample = c->nmi_polled = false;
    c->branch_irq = c->branch_nmi = false;
    c->result = NES_CPU_RUNNING;
}
void nes_cpu_set_irq(nes_cpu *c, bool asserted) { c->irq_line = asserted; }
void nes_cpu_set_nmi(nes_cpu *c, bool asserted) {
    if (asserted && !c->nmi_line)
        c->nmi_pending = true;
    c->nmi_line = asserted;
}
static void reset_cycle(nes_cpu *c) {
    switch (c->step++) {
    case 0:
    case 1:
        read_bus(c, c->pc);
        break;
    case 2:
    case 3:
    case 4:
        read_bus(c, (uint16_t)(0x100 | c->sp));
        c->sp--;
        break;
    case 5:
        c->operand = read_bus(c, 0xfffc);
        break;
    case 6:
        c->pc = (uint16_t)(c->operand | (uint16_t)read_bus(c, 0xfffd) << 8);
        c->status |= I;
        c->resetting = false;
        c->step = 0;
        break;
    }
}
static void push(nes_cpu *c, uint8_t v) {
    write_bus(c, (uint16_t)(0x100 | c->sp), v);
    c->sp--;
}
static uint8_t pull(nes_cpu *c) {
    c->sp++;
    return read_bus(c, (uint16_t)(0x100 | c->sp));
}
/* An NMI edge before the vector fetch can redirect an IRQ or BRK entry. */
static uint16_t interrupt_vector(nes_cpu *c, uint16_t vector) {
    if (vector == 0xfffe && c->nmi_sample && c->nmi_pending) {
        c->nmi_pending = false;
        return 0xfffa;
    }
    return vector;
}
static bool branch(nes_cpu *c, operation op) {
    switch (op) {
    case BPL:
        return !(c->status & N);
    case BMI:
        return c->status & N;
    case BVC:
        return !(c->status & V);
    case BVS:
        return c->status & V;
    case BCC:
        return !(c->status & C);
    case BCS:
        return c->status & C;
    case BNE:
        return !(c->status & Z);
    case BEQ:
        return c->status & Z;
    default:
        return false;
    }
}
static bool special(nes_cpu *c, operation op, mode m) {
    uint8_t s = c->step;
    if (m == REL) {
        if (s == 1) {
            c->operand = read_bus(c, c->pc++);
            if (!branch(c, op))
                c->step = 0;
            else
                c->step++;
        } else if (s == 2) {
            read_bus(c, c->pc);
            c->address = (uint16_t)(c->pc + (int8_t)c->operand);
            if ((c->pc & 0xff00) == (c->address & 0xff00)) {
                c->pc = c->address;
                c->step = 0;
            } else {
                c->pc = (c->pc & 0xff00) | (c->address & 0xff);
                c->step++;
            }
        } else {
            read_bus(c, c->pc);
            c->pc = c->address;
            c->step = 0;
        }
        return true;
    }
    if (op == JMP) {
        if (s == 1) {
            c->operand = read_bus(c, c->pc++);
            c->step++;
        } else if (s == 2) {
            c->address = (uint16_t)(c->operand | (uint16_t)read_bus(c, c->pc++) << 8);
            if (m == ABS) {
                c->pc = c->address;
                c->step = 0;
            } else
                c->step++;
        } else if (s == 3) {
            c->operand = read_bus(c, c->address);
            c->step++;
        } else {
            c->pc =
                (uint16_t)(c->operand |
                           (uint16_t)read_bus(c, (c->address & 0xff00) | ((c->address + 1) & 0xff))
                               << 8);
            c->step = 0;
        }
        return true;
    }
    if (op == JSR) {
        if (s == 1) {
            c->operand = read_bus(c, c->pc++);
            c->step++;
        } else if (s == 2) {
            read_bus(c, 0x100 | c->sp);
            c->step++;
        } else if (s == 3) {
            push(c, (uint8_t)(c->pc >> 8));
            c->step++;
        } else if (s == 4) {
            push(c, (uint8_t)c->pc);
            c->step++;
        } else {
            c->pc = (uint16_t)(c->operand | (uint16_t)read_bus(c, c->pc) << 8);
            c->step = 0;
        }
        return true;
    }
    if (op == RTS || op == RTI) {
        if (s == 1) {
            read_bus(c, c->pc);
            c->step++;
        } else if (s == 2) {
            read_bus(c, 0x100 | c->sp);
            c->step++;
        } else if (op == RTI && s == 3) {
            c->status = (uint8_t)((pull(c) & ~B) | U);
            c->step++;
        } else if ((op == RTS && s == 3) || (op == RTI && s == 4)) {
            c->operand = pull(c);
            c->step++;
        } else if ((op == RTS && s == 4) || (op == RTI && s == 5)) {
            c->pc = (uint16_t)(c->operand | (uint16_t)pull(c) << 8);
            if (op == RTI)
                c->step = 0;
            else
                c->step++;
        } else {
            read_bus(c, c->pc);
            c->pc++;
            c->step = 0;
        }
        return true;
    }
    if (op == BRK) {
        if (s == 1) {
            read_bus(c, c->pc++);
            c->step++;
        } else if (s == 2) {
            push(c, (uint8_t)(c->pc >> 8));
            c->step++;
        } else if (s == 3) {
            push(c, (uint8_t)c->pc);
            c->step++;
        } else if (s == 4) {
            c->interrupt_vector = interrupt_vector(c, 0xfffe);
            push(c, c->status | B | U);
            c->status |= I;
            c->step++;
        } else if (s == 5) {
            c->operand = read_bus(c, c->interrupt_vector);
            c->step++;
        } else {
            c->pc = (uint16_t)(c->operand |
                               (uint16_t)read_bus(c, c->interrupt_vector + 1) << 8);
            c->step = 0;
        }
        return true;
    }
    if (op == PHA || op == PHP || op == PLA || op == PLP) {
        if (s == 1) {
            read_bus(c, c->pc);
            c->step++;
        } else if (op == PHA || op == PHP) {
            push(c, op == PHA ? c->a : (uint8_t)(c->status | B | U));
            c->step = 0;
        } else if (s == 2) {
            read_bus(c, 0x100 | c->sp);
            c->step++;
        } else {
            uint8_t v = pull(c);
            if (op == PLA) {
                c->a = v;
                nz(c, v);
            } else
                c->status = (uint8_t)((v & ~B) | U);
            c->step = 0;
        }
        return true;
    }
    return false;
}

static nes_cpu_result execute_cycle(nes_cpu *c) {
    if (c->result != NES_CPU_RUNNING)
        return c->result;
    c->cycles++;
    if (c->resetting) {
        reset_cycle(c);
        return c->result;
    }
    if (c->step == 0) {
        c->opcode = read_bus(c, c->pc++);
        c->step = 1;
        return c->result;
    }
    instruction ins = instructions[c->opcode];
    operation op = ins.op;
    mode m = ins.mode;
    if (special(c, op, m))
        return c->result;
    if (op == KIL) {
        read_bus(c, c->pc);
        c->result = NES_CPU_HALTED;
        return c->result;
    }
    if (m == IMP || m == ACC) {
        read_bus(c, c->pc);
        if (m == ACC)
            c->a = modify(c, op, c->a);
        else
            implied(c, op);
        c->step = 0;
        return c->result;
    }
    if (m == IMM) {
        read_op(c, op, read_bus(c, c->pc++));
        c->step = 0;
        return c->result;
    }
    if (c->step == 20) {
        if (is_write(op)) {
            uint8_t v = write_value(c, op);
            uint16_t a = c->address;
            if (c->page_crossed && (op == AHX || op == SHX || op == SHY || op == TAS))
                a = (uint16_t)((v << 8) | (a & 255));
            write_bus(c, a, v);
            c->step = 0;
        } else {
            uint8_t v = read_bus(c, c->address);
            if (is_rmw(op)) {
                c->data = v;
                c->step = 21;
            } else {
                read_op(c, op, v);
                c->step = 0;
            }
        }
        return c->result;
    }
    if (c->step == 21) {
        write_bus(c, c->address, c->data);
        c->step = 22;
        return c->result;
    }
    if (c->step == 22) {
        c->data = modify(c, op, c->data);
        write_bus(c, c->address, c->data);
        c->step = 0;
        return c->result;
    }
    if (m == ZP || m == ZPX || m == ZPY) {
        if (c->step == 1) {
            c->operand = read_bus(c, c->pc++);
            if (m == ZP) {
                c->address = c->operand;
                c->step = 20;
            } else
                c->step++;
        } else {
            read_bus(c, c->operand);
            c->address = (uint8_t)(c->operand + (m == ZPX ? c->x : c->y));
            c->step = 20;
        }
    } else if (m == ABS || m == ABX || m == ABY) {
        if (c->step == 1) {
            c->operand = read_bus(c, c->pc++);
            c->step++;
        } else if (c->step == 2) {
            c->base = (uint16_t)(c->operand | (uint16_t)read_bus(c, c->pc++) << 8);
            c->address = (uint16_t)(c->base + (m == ABX ? c->x : m == ABY ? c->y : 0));
            c->page_crossed = (c->base & 0xff00) != (c->address & 0xff00);
            c->step = m == ABS ? 20 : 3;
        } else {
            uint16_t a = (uint16_t)((c->base & 0xff00) | (c->address & 0xff));
            uint8_t v = read_bus(c, a);
            if (!c->page_crossed && !is_write(op) && !is_rmw(op)) {
                read_op(c, op, v);
                c->step = 0;
            } else
                c->step = 20;
        }
    } else if (m == INX) {
        if (c->step == 1) {
            c->operand = read_bus(c, c->pc++);
            c->step++;
        } else if (c->step == 2) {
            read_bus(c, c->operand);
            c->operand = (uint8_t)(c->operand + c->x);
            c->step++;
        } else if (c->step == 3) {
            c->data = read_bus(c, c->operand);
            c->step++;
        } else {
            c->address =
                (uint16_t)(c->data | (uint16_t)read_bus(c, (uint8_t)(c->operand + 1)) << 8);
            c->step = 20;
        }
    } else if (m == INY) {
        if (c->step == 1) {
            c->operand = read_bus(c, c->pc++);
            c->step++;
        } else if (c->step == 2) {
            c->data = read_bus(c, c->operand);
            c->step++;
        } else if (c->step == 3) {
            c->base = (uint16_t)(c->data | (uint16_t)read_bus(c, (uint8_t)(c->operand + 1)) << 8);
            c->address = (uint16_t)(c->base + c->y);
            c->page_crossed = (c->base & 0xff00) != (c->address & 0xff00);
            c->step++;
        } else {
            uint8_t v = read_bus(c, (c->base & 0xff00) | (c->address & 0xff));
            if (!c->page_crossed && !is_write(op) && !is_rmw(op)) {
                read_op(c, op, v);
                c->step = 0;
            } else
                c->step = 20;
        }
    }
    return c->result;
}

nes_cpu_result nes_cpu_tick(nes_cpu *c) {
    if (c->result != NES_CPU_RUNNING)
        return c->result;
    if (!c->resetting && c->step == 0 && c->interrupt_step == 0 &&
        (c->nmi_polled || c->irq_pending)) {
        c->interrupt_vector = c->nmi_polled ? 0xfffa : 0xfffe;
        if (c->nmi_polled)
            c->nmi_pending = false;
        c->nmi_polled = false;
        c->irq_pending = false;
        c->interrupt_step = 1;
    }
    if (c->interrupt_step) {
        c->cycles++;
        switch (c->interrupt_step++) {
        case 1:
        case 2:
            read_bus(c, c->pc);
            break;
        case 3:
            push(c, (uint8_t)(c->pc >> 8));
            break;
        case 4:
            push(c, (uint8_t)c->pc);
            break;
        case 5:
            c->interrupt_vector = interrupt_vector(c, c->interrupt_vector);
            push(c, (uint8_t)((c->status & ~B) | U));
            c->status |= I;
            break;
        case 6:
            c->operand = read_bus(c, c->interrupt_vector);
            break;
        case 7:
            c->pc = (uint16_t)(c->operand | (uint16_t)read_bus(c, c->interrupt_vector + 1) << 8);
            c->interrupt_step = 0;
            break;
        }
        c->irq_sample = c->irq_line;
        c->nmi_sample = c->nmi_pending;
        return c->result;
    }
    bool was_resetting = c->resetting;
    uint8_t old_step = c->step, old_status = c->status;
    bool sampled_irq = c->irq_sample && !(old_status & I);
    bool sampled_nmi = c->nmi_sample;
    operation op = instructions[c->opcode].op;
    mode m = instructions[c->opcode].mode;
    if (!was_resetting && old_step && m == REL &&
        (old_step == 1 || old_step == 3)) {
        if (old_step == 1)
            c->branch_irq = c->branch_nmi = false;
        c->branch_irq |= sampled_irq;
        c->branch_nmi |= sampled_nmi;
    }
    nes_cpu_result result = execute_cycle(c);
    if (!was_resetting && old_step && c->step == 0 && result == NES_CPU_RUNNING) {
        if (op != BRK) {
            c->irq_pending = m == REL ? c->branch_irq : sampled_irq;
            c->nmi_polled = m == REL ? c->branch_nmi : sampled_nmi;
        }
    }
    c->irq_sample = c->irq_line;
    c->nmi_sample = c->nmi_pending;
    return result;
}
