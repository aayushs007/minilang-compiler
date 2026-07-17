#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum class OpCode : uint8_t {
    PUSH_CONST,   // operand: index into constant pool
    LOAD,         // operand: variable slot index
    STORE,        // operand: variable slot index
    ADD, SUB, MUL, DIV, MOD, NEG,
    CMP_EQ, CMP_NEQ, CMP_LT, CMP_GT, CMP_LE, CMP_GE,
    JMP,          // operand: absolute instruction index
    JMP_IF_FALSE, // operand: absolute instruction index
    PRINT,
    POP,
    HALT
};

struct Instruction {
    OpCode op;
    int operand = 0;  // meaning depends on opcode
};

struct Chunk {
    std::vector<Instruction> code;
    std::vector<double> constants;

    int addConstant(double v) {
        constants.push_back(v);
        return static_cast<int>(constants.size()) - 1;
    }
};
