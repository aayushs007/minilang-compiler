#pragma once
#include "token.hpp"
#include <vector>
#include <string>
#include <cctype>
#include <stdexcept>
#include <unordered_map>

class Lexer {
public:
    explicit Lexer(const std::string& src) : src_(src) {}

    std::vector<Token> tokenize() {
        std::vector<Token> out;
        while (true) {
            skipWhitespaceAndComments();
            if (pos_ >= src_.size()) {
                out.push_back({TokType::END, "", 0.0, line_});
                break;
            }
            char c = src_[pos_];
            if (std::isdigit(static_cast<unsigned char>(c))) {
                out.push_back(number());
            } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                out.push_back(identifierOrKeyword());
            } else {
                out.push_back(symbol());
            }
        }
        return out;
    }

private:
    std::string src_;
    size_t pos_ = 0;
    int line_ = 1;

    char peek(int off = 0) const {
        size_t p = pos_ + off;
        return p < src_.size() ? src_[p] : '\0';
    }

    void skipWhitespaceAndComments() {
        while (pos_ < src_.size()) {
            char c = src_[pos_];
            if (c == '\n') { line_++; pos_++; }
            else if (std::isspace(static_cast<unsigned char>(c))) { pos_++; }
            else if (c == '/' && peek(1) == '/') {
                while (pos_ < src_.size() && src_[pos_] != '\n') pos_++;
            } else break;
        }
    }

    Token number() {
        size_t start = pos_;
        while (pos_ < src_.size() && (std::isdigit(static_cast<unsigned char>(src_[pos_])) || src_[pos_] == '.')) pos_++;
        std::string text = src_.substr(start, pos_ - start);
        Token t{TokType::NUMBER, text, std::stod(text), line_};
        return t;
    }

    Token identifierOrKeyword() {
        size_t start = pos_;
        while (pos_ < src_.size() && (std::isalnum(static_cast<unsigned char>(src_[pos_])) || src_[pos_] == '_')) pos_++;
        std::string text = src_.substr(start, pos_ - start);
        static const std::unordered_map<std::string, TokType> kw = {
            {"if", TokType::KW_IF}, {"else", TokType::KW_ELSE},
            {"while", TokType::KW_WHILE}, {"print", TokType::KW_PRINT},
            {"var", TokType::KW_VAR}
        };
        auto it = kw.find(text);
        TokType tt = (it != kw.end()) ? it->second : TokType::IDENT;
        return Token{tt, text, 0.0, line_};
    }

    Token symbol() {
        char c = src_[pos_];
        int ln = line_;
        auto two = [&](TokType tt, const char* txt) -> Token {
            pos_ += 2; return Token{tt, txt, 0.0, ln};
        };
        switch (c) {
            case '+': pos_++; return Token{TokType::PLUS, "+", 0.0, ln};
            case '-': pos_++; return Token{TokType::MINUS, "-", 0.0, ln};
            case '*': pos_++; return Token{TokType::STAR, "*", 0.0, ln};
            case '/': pos_++; return Token{TokType::SLASH, "/", 0.0, ln};
            case '%': pos_++; return Token{TokType::PERCENT, "%", 0.0, ln};
            case '(': pos_++; return Token{TokType::LPAREN, "(", 0.0, ln};
            case ')': pos_++; return Token{TokType::RPAREN, ")", 0.0, ln};
            case '{': pos_++; return Token{TokType::LBRACE, "{", 0.0, ln};
            case '}': pos_++; return Token{TokType::RBRACE, "}", 0.0, ln};
            case ';': pos_++; return Token{TokType::SEMI, ";", 0.0, ln};
            case '=':
                if (peek(1) == '=') return two(TokType::EQ, "==");
                pos_++; return Token{TokType::ASSIGN, "=", 0.0, ln};
            case '!':
                if (peek(1) == '=') return two(TokType::NEQ, "!=");
                break;
            case '<':
                if (peek(1) == '=') return two(TokType::LE, "<=");
                pos_++; return Token{TokType::LT, "<", 0.0, ln};
            case '>':
                if (peek(1) == '=') return two(TokType::GE, ">=");
                pos_++; return Token{TokType::GT, ">", 0.0, ln};
        }
        throw std::runtime_error("Lexer error: unexpected character '" + std::string(1, c) + "' at line " + std::to_string(ln));
    }
};
