#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


constexpr uint16_t IMM_MASK = 0xff;
constexpr uint16_t RD_BIT_LOW = 8;
constexpr uint16_t LOW_RD_MASK = 0x700;

enum OperandType { OP_IMM, OP_REG, OP_PC, OP_SP, OP_MEM, OP_LABEL };

enum ConditionCode {
        AL = 0, // always = unconditional
        EQ,
        NE,
        GT,
        GE,
        LT,
        LE
};

enum SizeQualifier { NARROW, WIDE };

struct Instruction {
        const char *mnemonic;

        uint32_t opcode;
        enum ConditionCode cc;
        enum SizeQualifier s;

        int operand_count;
        enum OperandType operand_types[3];
        uint32_t params[3];

        bool single_pass;
        size_t length;


        uint32_t (*encoder)(struct Instruction *instr);
};

uint32_t encode_imm8(struct Instruction *instr) {
        uint32_t instruction = instr->opcode;

        instr->length += 2;
        if (!instr->single_pass) {
                return instruction;
        }
}

uint32_t encode_imm8_to_rdn(struct Instruction *instr) {
        uint32_t instruction = instr->opcode;


        return 0;
}

uint32_t encode_rn_imm3_to_rd(struct Instruction *instr) { return 0; }

uint32_t encode_rm_rn_to_rt(struct Instruction *instr) { return 0; }


struct Instruction instr_lookup[] = {
        {
                // movs Rd, #imm8
                .mnemonic = "movs",
                .opcode = 0x2000,
                .operand_types = {OP_REG, OP_IMM},
                .operand_count = 2,
                .encoder = encode_imm8_to_rdn,
        },
        {
                // add Rd, PC, #imm8 <=> adr Rd, label
                .mnemonic = "add",
                .opcode = 0xa000,
                .operand_types = {OP_REG, OP_PC, OP_IMM},
                .operand_count = 2,
                .encoder = encode_imm8_to_rdn,
        },
        {
                // adds Rd, #imm8
                .mnemonic = "adds",
                .opcode = 0x3000,
                .operand_types = {OP_REG, OP_IMM},
                .operand_count = 2,
                .encoder = encode_imm8_to_rdn,
        },
        {
                // adds Rd, Rn, #imm3
                .mnemonic = "add",
                .opcode = 0x1c,
                .operand_types = {OP_REG, OP_REG, OP_IMM},
                .operand_count = 3,
                .encoder = encode_rn_imm3_to_rd,
        },
        {
                // subs Rd, #imm8
                .mnemonic = "subs",
                .opcode = 0x3800,
                .operand_types = {OP_REG, OP_IMM},
                .operand_count = 2,
                .encoder = encode_imm8_to_rdn,
        },
        {
                // cmp Rd, #imm8
                .mnemonic = "cmp",
                .opcode = 0x2800,
                .operand_types = {OP_REG, OP_IMM},
                .operand_count = 2,
                .encoder = encode_imm8_to_rdn,
        },
        {
                // ldrb Rt, [Rn, Rm]
                .mnemonic = "ldrb",
                .opcode = 0x5c00,
                .operand_types = {OP_REG, OP_REG, OP_REG},
                .operand_count = 3,
                .encoder = encode_rm_rn_to_rt,
        },
        {
                // b<cc> label (pc relative, -256 to 254)
                // imm32 = SignExtend(imm8:'0', 32);
                .mnemonic = "b",
                .opcode = 0xd000,
                .operand_types = {OP_IMM},
                .encoder = encode_imm8,
        },
};


int assemble_line(char *line, uint16_t *buffer) {
        static int address = 0;
        static int index = 0;
        const int line_begin = strspn(line, " \t");
        const char *instr = strtok(line + line_begin, " \t");
        if (!instr) {
                return -1;
        }

        if (instr[0] == '.' || instr[0] == '\n') {
                return -1;
        }

        // determine operands
        const char *operands[3] = {};
        int i = 0;
        char *op;
        while ((op = strtok(nullptr, ",")) != nullptr && i < 3) {
                i += 1;

                op = op + strcspn(op, " \t");
                op[strcspn(op, " \t")] = 0;

                // todo, check if exists?

                // either register, number or label
                if (op[0] == 'r') {
                }
                else if (op[0] >= '0' && op[0] <= '9') {
                }
                else if ((op[0] >= 'a' && op[0] <= 'z') || op[0] == '_' || op[0] == '.') {
                }
        }


        return 0;
}

int main(int argc, char *argv[]) {
        if (argc < 2) {
                dprintf(2, "Not enough parameters supplied.\n\tUsage: %s [file]", argv[0]);
                return -1;
        }

        int fd = open(argv[1], O_RDONLY, 0);
        if (fd < 0) {
                dprintf(2, "No such file: %s", argv[1]);
                return -1;
        }

        uint16_t code_buffer[128];
        char line[128];

        char c[1];
        int i = 0;
        int j = 1;
        while (read(fd, c, 1) > 0) {
                if (c[0] == '\n') {
                        line[i] = 0;
                        printf("Got line %i: %s\n", j, line);
                        assemble_line(line, code_buffer);

                        i = 0;
                        j += 1;
                        continue;
                }
                line[i] = c[0];

                i += 1;
        }
        close(fd);

        fd = open("asm.out", O_CREAT | O_WRONLY, 0644);
        if (fd < 0) {
                dprintf(2, "Unexpected error when creating output file.");
                return -1;
        }
        write(fd, code_buffer, 256);

        close(fd);
        return 0;
}
