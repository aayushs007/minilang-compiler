#pragma once
#include "ast.hpp"
#include "bytecode.hpp"
#include <unordered_map>
#include <stdexcept>

class Compiler {
public:
    Chunk compile(const NodePtr& program) {
        chunk_ = Chunk{};
        compileBlock(program);
        emit(OpCode::HALT);
        return chunk_;
    }

private:
    Chunk chunk_;
    std::unordered_map<std::string, int> slots_;

    int slotFor(const std::string& name) {
        auto it = slots_.find(name);
        if (it != slots_.end()) return it->second;
        int idx = static_cast<int>(slots_.size());
        slots_[name] = idx;
        return idx;
    }

    void emit(OpCode op, int operand = 0) {
        chunk_.code.push_back({op, operand});
    }

    int here() const { return static_cast<int>(chunk_.code.size()); }

    void patchJumpTo(int instrIndex, int target) {
        chunk_.code[instrIndex].operand = target;
    }

    void compileBlock(const NodePtr& block) {
        for (auto& stmt : block->children) compileStmt(stmt);
    }

    void compileStmt(const NodePtr& n) {
        switch (n->kind) {
            case NodeKind::VAR_DECL: {
                int slot = slotFor(n->name);
                if (!n->children.empty()) {
                    compileExpr(n->children[0]);
                } else {
                    int c = chunk_.addConstant(0.0);
                    emit(OpCode::PUSH_CONST, c);
                }
                emit(OpCode::STORE, slot);
                break;
            }
            case NodeKind::ASSIGN: {
                compileExpr(n->children[0]);
                int slot = slotFor(n->name);
                emit(OpCode::STORE, slot);
                break;
            }
            case NodeKind::PRINT: {
                compileExpr(n->children[0]);
                emit(OpCode::PRINT);
                break;
            }
            case NodeKind::IF: {
                compileExpr(n->children[0]);              // cond
                int jFalse = here(); emit(OpCode::JMP_IF_FALSE, -1);
                compileBlock(n->children[1]);              // then
                if (n->children.size() == 3) {
                    int jEnd = here(); emit(OpCode::JMP, -1);
                    patchJumpTo(jFalse, here());
                    compileBlock(n->children[2]);          // else
                    patchJumpTo(jEnd, here());
                } else {
                    patchJumpTo(jFalse, here());
                }
                break;
            }
            case NodeKind::WHILE: {
                int loopStart = here();
                compileExpr(n->children[0]);               // cond
                int jFalse = here(); emit(OpCode::JMP_IF_FALSE, -1);
                compileBlock(n->children[1]);               // body
                emit(OpCode::JMP, loopStart);
                patchJumpTo(jFalse, here());
                break;
            }
            case NodeKind::BLOCK: {
                compileBlock(n);
                break;
            }
            default:
                throw std::runtime_error("Compiler: unexpected statement node");
        }
    }

    void compileExpr(const NodePtr& n) {
        switch (n->kind) {
            case NodeKind::NUMBER: {
                int c = chunk_.addConstant(n->numValue);
                emit(OpCode::PUSH_CONST, c);
                break;
            }
            case NodeKind::VAR: {
                emit(OpCode::LOAD, slotFor(n->name));
                break;
            }
            case NodeKind::BINOP: {
                if (n->op == "neg") {
                    compileExpr(n->children[0]);
                    emit(OpCode::NEG);
                    break;
                }
                compileExpr(n->children[0]);
                compileExpr(n->children[1]);
                if (n->op == "+") emit(OpCode::ADD);
                else if (n->op == "-") emit(OpCode::SUB);
                else if (n->op == "*") emit(OpCode::MUL);
                else if (n->op == "/") emit(OpCode::DIV);
                else if (n->op == "%") emit(OpCode::MOD);
                else if (n->op == "==") emit(OpCode::CMP_EQ);
                else if (n->op == "!=") emit(OpCode::CMP_NEQ);
                else if (n->op == "<") emit(OpCode::CMP_LT);
                else if (n->op == ">") emit(OpCode::CMP_GT);
                else if (n->op == "<=") emit(OpCode::CMP_LE);
                else if (n->op == ">=") emit(OpCode::CMP_GE);
                else throw std::runtime_error("Compiler: unknown operator '" + n->op + "'");
                break;
            }
            default:
                throw std::runtime_error("Compiler: unexpected expression node");
        }
    }
};
