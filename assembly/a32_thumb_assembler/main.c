#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>


constexpr uint16_t IMM_MASK = 0xff;
constexpr uint16_t RD_BIT_LOW = 8;
constexpr uint16_t LOW_RD_MASK = 0x700;

enum OperandType { OP_IMM, OP_REG, OP_PC, OP_SP, OP_MEM, OP_LABEL };

struct Operand {
        enum OperandType type;
        const char *val;
};

enum ConditionCode { AL = 0, EQ, NE, GT, GE, LT, LE };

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

enum Param_DFA_State { ERR = 0, SQ0, SQ1, SQ2, SQ3, SQ4, SQ5, SQ6, SQ7, SQ8, REG, IMM, LBL };

/*Abstraction Classes*/
enum Param_DFA_Transitions { TR_EMPTY = 0, TR_R, TR_09, TR_AZ, TR_FLOOR, TR_DOT, TR_HASH };

enum Param_DFA_State param_dfa[][9] = {
        /*
         * SQ0: init
         * SQ1: r
         * SQ2: r[0-9]
         * SQ3: r[0-9][0-9]
         * SQ4: [a-z_][a-z_0-9]*
         * SQ5: #[a-z0-9] check for conversion error later on*
         * */
        [ERR] = {},
        [SQ0] = {[TR_R] = SQ1, [TR_HASH] = SQ5, [TR_AZ] = SQ4, [TR_FLOOR] = SQ4, [TR_DOT] = SQ4},
        /* Accept register */
        [SQ1] = {[TR_R] = SQ4, [TR_09] = SQ2, [TR_AZ] = SQ4, [TR_FLOOR] = SQ4},
        [SQ2] = {[TR_R] = SQ4, [TR_09] = SQ3, [TR_AZ] = SQ4, [TR_FLOOR] = SQ4, [TR_EMPTY] = REG},
        [SQ3] = {[TR_R] = SQ4, [TR_09] = SQ4, [TR_AZ] = SQ4, [TR_FLOOR] = SQ4, [TR_EMPTY] = REG},
        /* Accept label */
        [SQ4] = {[TR_R] = SQ4, [TR_09] = SQ4, [TR_AZ] = SQ4, [TR_FLOOR] = SQ4, [TR_EMPTY] = LBL},
        /* Accept immediate */
        [SQ5] = {[TR_R] = SQ5, [TR_09] = SQ5, [TR_AZ] = SQ5, [TR_EMPTY] = IMM},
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

int assemble_line(char *line, uint16_t *buffer, const char *file, const unsigned int lineno) {
        static int address = 0;
        char *comment = strstr(line, "//");
        if (comment) {
                *comment = 0;
        }

        const int line_begin = strspn(line, " \t");
        const char *instr = strtok(line + line_begin, " \t");
        if (!instr) {
                return -1;
        }

        if (instr[0] == '.' || instr[0] == '\n') {
                return -1;
        }

        // determine operands
        struct Operand operands[3] = {};
        int i = 0;
        char *op;
        while ((op = strtok(nullptr, ",")) != nullptr && i < 3) {

                op = op + strspn(op, " \t");
                op[strcspn(op, " \t")] = 0;

                enum Param_DFA_State state = SQ0;

                for (int j = 0; j <= strlen(op); ++j) {
                        char c = op[j];

                        if (c == 'r' || c == 'R') {
                                state = param_dfa[state][TR_R];
                        }
                        else if (c == '#') {
                                state = param_dfa[state][TR_HASH];
                        }
                        else if (c >= '0' && c <= '9') {
                                state = param_dfa[state][TR_09];
                        }
                        else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
                                state = param_dfa[state][TR_AZ];
                        }
                        else if (c == '_') {
                                state = param_dfa[state][TR_FLOOR];
                        }
                        else if (c == '.') {
                                state = param_dfa[state][TR_DOT];
                        }
                        else if (c == 0) {
                                state = param_dfa[state][TR_EMPTY];
                        }
                }

                enum OperandType type;
                switch (state) {
                        case REG:
                                type = OP_REG;
                                break;
                        case IMM:
                                type = OP_IMM;
                                break;
                        case LBL:
                                if (strcasecmp(op, "sp") == 0 || strcasecmp(op, "fp") == 0 ||
                                    strcasecmp(op, "lr") == 0 || strcasecmp(op, "pc") == 0) {
                                        type = OP_REG;
                                }
                                else {
                                        type = OP_LABEL;
                                }
                                break;
                        default:
                                dprintf(2, "Unrecognized operand `%s` @ %s:%i", op, file, lineno);
                                return -1;
                }

                operands[i] = (struct Operand) {.type = type, .val = op};

                i += 1;
        }

        printf("\t\x1b[91m[A]: Instr: %s\t", instr);
        if (i) {
                printf("Oper: {");
        }
        for (int j = 0; j < i; ++j) {
                char *typename;
                switch (operands[j].type) {
                        case OP_IMM:
                                typename = "IMM";
                                break;
                        case OP_REG:
                                typename = "REG";
                                break;
                        case OP_LABEL:
                                typename = "LABEL";
                                break;
                        default:
                                typename = "??";
                }

                printf("%s: %s, ", typename, operands[j].val);
        }
        if (i) {
                printf("\b\b}\n\x1b[0m");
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
                        assemble_line(line, code_buffer, argv[1], j);
                        printf("\n");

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
