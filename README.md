# 8-bit Language Compiler

A compiler for a custom 8-bit language targeting the Motorola 68HC11
microcontroller. The pipeline is:

```
Source code -> Flex (lexical) -> Bison (syntactic) -> Semantic analysis -> TAC -> 68HC11 assembly
```

Lexical and syntactic analysis are implemented. Semantic analysis and code
generation are in progress.

## Requirements

- `flex` (lexical analyzer generator)
- `bison` (parser generator)
- `gcc` (or `clang`) — a C compiler

## Files

- `lexer_bison.l` — lexical analyzer (returns tokens to the parser)
- `parser.y` — syntactic analyzer (grammar and error reporting)
- `test-valid.src` — a valid program
- `test-syntax.src` — a program with a syntax error
- `test-grammar.src` — a program with a grammar (structural) error

## Build

Run these three commands in order:

```
bison -d parser.y
flex -o lex.yy.c lexer_bison.l
gcc -o compiler parser.tab.c lex.yy.c
```

This produces an executable named `compiler`.

## Run

The compiler reads the source program from standard input:

```
./compiler < test-valid.src
```

To show the program and its output together:

```
cat test-valid.src && echo "---" && ./compiler < test-valid.src
```

## Expected results

| Program            | Expected output                                                                |
| ------------------ | ------------------------------------------------------------------------------ |
| `test-valid.src`   | `Parsing finished with no errors.`                                             |
| `test-syntax.src`  | `Syntax error (line 2): syntax error, unexpected SEMICOLON`                    |
| `test-grammar.src` | `Syntax error (line 3): syntax error, unexpected UINT8, expecting end of file` |

### Note on the two error types

Both errors are detected by Bison, but we distinguish them by their nature:

- **Syntax error:** an unexpected token at a low level (e.g. an assignment with
  no right-hand side: `counter = ;`).
- **Grammar error:** every token is valid, but the overall structure breaks a
  language rule (e.g. a declaration placed after a statement, when declarations
  must all come first). The message _expecting end of file_ reflects this.

## Language overview

- Global 8-bit variables only: `int8` (signed, -128..127) and `uint8` (unsigned, 0..255)
- Assignment `=`; arithmetic `+` `-`; bitwise `&` `|` `^`
- Control flow with labels (`name:`), `goto name;`, and `if expr rel expr goto name;`
- Relational operators: `==` `!=` `<` `<=` `>` `>=`
- Line comments with `//`; hexadecimal literals with `0x`
