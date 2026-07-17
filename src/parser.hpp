#pragma once
#include "token.hpp"
#include "ast.hpp"
#include <vector>
#include <stdexcept>

// Grammar (precedence climbing style):
//   program    := statement* END
//   statement  := "var" IDENT ("=" expr)? ";"
//               | IDENT "=" expr ";"
//               | "if" "(" expr ")" block ("else" block)?
//               | "while" "(" expr ")" block
//               | "print" "(" expr ")" ";"
//               | block
//   block      := "{" statement* "}"
//   expr       := equality
//   equality   := comparison (("==" | "!=") comparison)*
//   comparison := term (("<" | ">" | "<=" | ">=") term)*
//   term       := factor (("+" | "-") factor)*
//   factor     := unary (("*" | "/" | "%") unary)*
//   unary      := "-" unary | primary
//   primary    := NUMBER | IDENT | "(" expr ")"

class Parser {
public:
    explicit Parser(std::vector<Token> toks) : toks_(std::move(toks)) {}

    NodePtr parseProgram() {
        auto block = Node::make(NodeKind::BLOCK);
        while (!check(TokType::END)) {
            block->children.push_back(statement());
        }
        return block;
    }

private:
    std::vector<Token> toks_;
    size_t pos_ = 0;

    const Token& cur() const { return toks_[pos_]; }
    bool check(TokType t) const { return cur().type == t; }

    const Token& advance() { return toks_[pos_++]; }

    const Token& expect(TokType t, const std::string& what) {
        if (!check(t)) {
            throw std::runtime_error("Parse error at line " + std::to_string(cur().line) +
                                     ": expected " + what + " but got '" + cur().text + "'");
        }
        return advance();
    }

    NodePtr statement() {
        if (check(TokType::KW_VAR)) return varDecl();
        if (check(TokType::KW_IF)) return ifStmt();
        if (check(TokType::KW_WHILE)) return whileStmt();
        if (check(TokType::KW_PRINT)) return printStmt();
        if (check(TokType::LBRACE)) return block();
        if (check(TokType::IDENT)) return assignStmt();
        throw std::runtime_error("Parse error at line " + std::to_string(cur().line) +
                                  ": unexpected token '" + cur().text + "'");
    }

    NodePtr block() {
        expect(TokType::LBRACE, "'{'");
        auto b = Node::make(NodeKind::BLOCK);
        while (!check(TokType::RBRACE)) b->children.push_back(statement());
        expect(TokType::RBRACE, "'}'");
        return b;
    }

    NodePtr varDecl() {
        expect(TokType::KW_VAR, "'var'");
        std::string name = expect(TokType::IDENT, "identifier").text;
        auto n = Node::make(NodeKind::VAR_DECL);
        n->name = name;
        if (check(TokType::ASSIGN)) {
            advance();
            n->children.push_back(expr());
        }
        expect(TokType::SEMI, "';'");
        return n;
    }

    NodePtr assignStmt() {
        std::string name = expect(TokType::IDENT, "identifier").text;
        expect(TokType::ASSIGN, "'='");
        auto n = Node::make(NodeKind::ASSIGN);
        n->name = name;
        n->children.push_back(expr());
        expect(TokType::SEMI, "';'");
        return n;
    }

    NodePtr ifStmt() {
        expect(TokType::KW_IF, "'if'");
        expect(TokType::LPAREN, "'('");
        auto cond = expr();
        expect(TokType::RPAREN, "')'");
        auto thenB = block();
        auto n = Node::make(NodeKind::IF);
        n->children.push_back(cond);
        n->children.push_back(thenB);
        if (check(TokType::KW_ELSE)) {
            advance();
            n->children.push_back(block());
        }
        return n;
    }

    NodePtr whileStmt() {
        expect(TokType::KW_WHILE, "'while'");
        expect(TokType::LPAREN, "'('");
        auto cond = expr();
        expect(TokType::RPAREN, "')'");
        auto body = block();
        auto n = Node::make(NodeKind::WHILE);
        n->children.push_back(cond);
        n->children.push_back(body);
        return n;
    }

    NodePtr printStmt() {
        expect(TokType::KW_PRINT, "'print'");
        expect(TokType::LPAREN, "'('");
        auto e = expr();
        expect(TokType::RPAREN, "')'");
        expect(TokType::SEMI, "';'");
        auto n = Node::make(NodeKind::PRINT);
        n->children.push_back(e);
        return n;
    }

    NodePtr expr() { return equality(); }

    NodePtr equality() {
        auto left = comparison();
        while (check(TokType::EQ) || check(TokType::NEQ)) {
            std::string op = advance().text;
            auto right = comparison();
            auto n = Node::make(NodeKind::BINOP);
            n->op = op; n->children = {left, right};
            left = n;
        }
        return left;
    }

    NodePtr comparison() {
        auto left = term();
        while (check(TokType::LT) || check(TokType::GT) || check(TokType::LE) || check(TokType::GE)) {
            std::string op = advance().text;
            auto right = term();
            auto n = Node::make(NodeKind::BINOP);
            n->op = op; n->children = {left, right};
            left = n;
        }
        return left;
    }

    NodePtr term() {
        auto left = factor();
        while (check(TokType::PLUS) || check(TokType::MINUS)) {
            std::string op = advance().text;
            auto right = factor();
            auto n = Node::make(NodeKind::BINOP);
            n->op = op; n->children = {left, right};
            left = n;
        }
        return left;
    }

    NodePtr factor() {
        auto left = unary();
        while (check(TokType::STAR) || check(TokType::SLASH) || check(TokType::PERCENT)) {
            std::string op = advance().text;
            auto right = unary();
            auto n = Node::make(NodeKind::BINOP);
            n->op = op; n->children = {left, right};
            left = n;
        }
        return left;
    }

    NodePtr unary() {
        if (check(TokType::MINUS)) {
            advance();
            auto operand = unary();
            auto n = Node::make(NodeKind::BINOP);
            n->op = "neg";
            n->children = {operand};
            return n;
        }
        return primary();
    }

    NodePtr primary() {
        if (check(TokType::NUMBER)) {
            auto t = advance();
            auto n = Node::make(NodeKind::NUMBER);
            n->numValue = t.num;
            return n;
        }
        if (check(TokType::IDENT)) {
            auto t = advance();
            auto n = Node::make(NodeKind::VAR);
            n->name = t.text;
            return n;
        }
        if (check(TokType::LPAREN)) {
            advance();
            auto e = expr();
            expect(TokType::RPAREN, "')'");
            return e;
        }
        throw std::runtime_error("Parse error at line " + std::to_string(cur().line) +
                                  ": unexpected token '" + cur().text + "' in expression");
    }
};
