# MiniLang

A small imperative programming language, implemented end-to-end in C++17:
**lexer → recursive-descent parser → AST → bytecode compiler → stack-based
virtual machine.**

MiniLang supports variables, arithmetic and comparison operators, `if`/`else`,
`while` loops, and `print`. It's intentionally minimal so the whole pipeline
stays readable, while still exercising the core ideas behind real compilers
and interpreters (CPython's bytecode VM, the JVM, Lua's VM, etc. all follow
this same shape).

## Why this project

This was built as a from-scratch exercise in the classic "front end / back
end" split of a language implementation:

- **Front end** (`lexer.hpp`, `parser.hpp`, `ast.hpp`): turns source text into
  a tree that represents *what the program means*, independent of how it will
  be executed.
- **Back end** (`compiler.hpp`, `bytecode.hpp`, `vm.hpp`): turns that tree into
  a flat sequence of stack-machine instructions and executes them, including
  jump-patching for control flow (`if`/`else`/`while`) — the same technique
  used by real bytecode compilers to resolve forward jumps whose targets
  aren't known until the enclosing block has been compiled.

## Architecture

```
source (.mini file)
      │
      ▼
   Lexer          tokenizes into Token stream (token.hpp / lexer.hpp)
      │
      ▼
   Parser         recursive-descent parse → AST (ast.hpp / parser.hpp)
      │
      ▼
   Compiler       AST → stack bytecode + constant pool (compiler.hpp)
      │
      ▼
   VM             executes bytecode on an operand stack (vm.hpp)
      │
      ▼
    output
```

### Grammar

```
program    := statement* EOF
statement  := "var" IDENT ("=" expr)? ";"
            | IDENT "=" expr ";"
            | "if" "(" expr ")" block ("else" block)?
            | "while" "(" expr ")" block
            | "print" "(" expr ")" ";"
            | block
block      := "{" statement* "}"
expr       := equality
equality   := comparison (("==" | "!=") comparison)*
comparison := term (("<" | ">" | "<=" | ">=") term)*
term       := factor (("+" | "-") factor)*
factor     := unary (("*" | "/" | "%") unary)*
unary      := "-" unary | primary
primary    := NUMBER | IDENT | "(" expr ")"
```

Operator precedence is enforced structurally by the parser (precedence
climbing via nested grammar rules) rather than with a precedence table, which
keeps the recursive-descent implementation straightforward to follow.

### Bytecode instruction set

| Opcode          | Effect                                             |
|-----------------|-----------------------------------------------------|
| `PUSH_CONST`    | push `constants[operand]` onto the stack             |
| `LOAD`          | push `vars[operand]`                                 |
| `STORE`         | pop value, store into `vars[operand]`                |
| `ADD/SUB/MUL/DIV/MOD/NEG` | arithmetic on top-of-stack operand(s)        |
| `CMP_EQ/NEQ/LT/GT/LE/GE`  | comparisons, push `1.0`/`0.0`                 |
| `JMP`           | unconditional jump to instruction index `operand`    |
| `JMP_IF_FALSE`  | pop condition; jump if falsy                         |
| `PRINT`         | pop and print top-of-stack                           |
| `HALT`          | stop execution                                       |

`if`/`else` and `while` are compiled by emitting a conditional jump with a
placeholder target, compiling the body, then **patching** the jump operand
once the target address is known — the standard technique for resolving
forward references in a single-pass bytecode compiler.

## Build & run

```bash
make            # builds ./minilang
./minilang examples/fib.mini
```

or directly:

```bash
g++ -std=c++17 -O2 -o minilang src/main.cpp
./minilang examples/prime.mini
```

## Tests

```bash
make test
```

Runs `tests/run_tests.sh`, which builds the interpreter and checks the
output of each example program against known-correct values (Fibonacci,
primality sieve, nested if/else).

## Example program

```c
// Iterative Fibonacci
var n = 10;
var a = 0;
var b = 1;
var i = 0;
while (i < n) {
    var temp = a + b;
    a = b;
    b = temp;
    i = i + 1;
}
print(a);   // 55
```

More examples in `examples/`: `fib.mini`, `prime.mini`, `ifelse.mini`.

## Possible extensions

- Functions and call frames (would require a call stack beyond the flat
  variable-slot table currently used)
- String and boolean as first-class types instead of doubles
- A simple type checker before code generation
- A disassembler that prints a `Chunk` in human-readable form for debugging

## License

MIT — see [LICENSE](LICENSE).
