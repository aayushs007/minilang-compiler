#pragma once
#include <memory>
#include <string>
#include <vector>

enum class NodeKind {
    NUMBER, VAR, BINOP,
    ASSIGN, VAR_DECL,
    IF, WHILE, PRINT, BLOCK
};

struct Node {
    NodeKind kind;

    // Literals / identifiers
    double numValue = 0.0;
    std::string name;

    // BinOp: operator text ("+", "==", etc.)
    std::string op;

    // Generic children (used differently depending on kind):
    // BINOP:      left = children[0], right = children[1]
    // ASSIGN:     value = children[0]
    // VAR_DECL:   init  = children[0] (may be null)
    // IF:         cond=children[0], thenBlock=children[1], elseBlock=children[2] (optional)
    // WHILE:      cond=children[0], body=children[1]
    // PRINT:      expr=children[0]
    // BLOCK:      statements = children
    std::vector<std::shared_ptr<Node>> children;

    static std::shared_ptr<Node> make(NodeKind k) {
        auto n = std::make_shared<Node>();
        n->kind = k;
        return n;
    }
};
using NodePtr = std::shared_ptr<Node>;
