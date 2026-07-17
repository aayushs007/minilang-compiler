#pragma once
#include "bytecode.hpp"
#include <vector>
#include <iostream>
#include <stdexcept>
#include <cmath>

class VM {
public:
    void run(const Chunk& chunk) {
        std::vector<double> stack;
        std::vector<double> vars(64, 0.0); // fixed slot table; grows if needed
        size_t ip = 0;

        auto pop = [&]() -> double {
            if (stack.empty()) throw std::runtime_error("VM: stack underflow");
            double v = stack.back(); stack.pop_back();
            return v;
        };

        while (true) {
            if (ip >= chunk.code.size()) throw std::runtime_error("VM: instruction pointer out of range");
            const Instruction& in = chunk.code[ip];
            switch (in.op) {
                case OpCode::PUSH_CONST:
                    stack.push_back(chunk.constants[in.operand]);
                    ip++; break;
                case OpCode::LOAD:
                    ensureSlot(vars, in.operand);
                    stack.push_back(vars[in.operand]);
                    ip++; break;
                case OpCode::STORE: {
                    ensureSlot(vars, in.operand);
                    double v = pop();
                    vars[in.operand] = v;
                    ip++; break;
                }
                case OpCode::ADD: { double b = pop(), a = pop(); stack.push_back(a + b); ip++; break; }
                case OpCode::SUB: { double b = pop(), a = pop(); stack.push_back(a - b); ip++; break; }
                case OpCode::MUL: { double b = pop(), a = pop(); stack.push_back(a * b); ip++; break; }
                case OpCode::DIV: {
                    double b = pop(), a = pop();
                    if (b == 0.0) throw std::runtime_error("VM: division by zero");
                    stack.push_back(a / b); ip++; break;
                }
                case OpCode::MOD: {
                    double b = pop(), a = pop();
                    if (b == 0.0) throw std::runtime_error("VM: modulo by zero");
                    stack.push_back(std::fmod(a, b)); ip++; break;
                }
                case OpCode::NEG: { double a = pop(); stack.push_back(-a); ip++; break; }
                case OpCode::CMP_EQ:  { double b = pop(), a = pop(); stack.push_back(a == b ? 1.0 : 0.0); ip++; break; }
                case OpCode::CMP_NEQ: { double b = pop(), a = pop(); stack.push_back(a != b ? 1.0 : 0.0); ip++; break; }
                case OpCode::CMP_LT:  { double b = pop(), a = pop(); stack.push_back(a < b ? 1.0 : 0.0); ip++; break; }
                case OpCode::CMP_GT:  { double b = pop(), a = pop(); stack.push_back(a > b ? 1.0 : 0.0); ip++; break; }
                case OpCode::CMP_LE:  { double b = pop(), a = pop(); stack.push_back(a <= b ? 1.0 : 0.0); ip++; break; }
                case OpCode::CMP_GE:  { double b = pop(), a = pop(); stack.push_back(a >= b ? 1.0 : 0.0); ip++; break; }
                case OpCode::JMP:
                    ip = static_cast<size_t>(in.operand); break;
                case OpCode::JMP_IF_FALSE: {
                    double c = pop();
                    if (c == 0.0) ip = static_cast<size_t>(in.operand);
                    else ip++;
                    break;
                }
                case OpCode::PRINT: {
                    double v = pop();
                    if (v == static_cast<long long>(v))
                        std::cout << static_cast<long long>(v) << "\n";
                    else
                        std::cout << v << "\n";
                    ip++; break;
                }
                case OpCode::POP: pop(); ip++; break;
                case OpCode::HALT: return;
            }
        }
    }

private:
    static void ensureSlot(std::vector<double>& vars, int idx) {
        if (idx >= static_cast<int>(vars.size())) vars.resize(idx + 1, 0.0);
    }
};
