#pragma once
#include <string>

enum class TokType {
    NUMBER, IDENT,
    PLUS, MINUS, STAR, SLASH, PERCENT,
    ASSIGN, EQ, NEQ, LT, GT, LE, GE,
    LPAREN, RPAREN, LBRACE, RBRACE, SEMI,
    KW_IF, KW_ELSE, KW_WHILE, KW_PRINT, KW_VAR,
    END
};

struct Token {
    TokType type;
    std::string text;   // raw lexeme (identifier name, operator, etc.)
    double num = 0.0;    // filled in for NUMBER tokens
    int line = 0;
};
