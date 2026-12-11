# 8-bit Language Compiler

A compiler front end for an 8-bit programmer's calculator language. Its memory
model follows the Motorola 68HC11 microcontroller. The project scope ends at
three-address code (TAC):

```
Source code -> Flex (lexical) -> Bison (syntactic) -> Semantic analysis -> TAC
```

Lexical and syntactic analysis are implemented. Semantic analysis and TAC
generation are in progress.

## Requirements

- `flex` (lexical analyzer generator)
- `bison` (parser generator)
- `gcc` (or `clang`) — a C compiler

## Files

- `lexer_bison.l` — lexical analyzer (returns tokens to the parser)
- `parser.y` — syntactic and semantic analyzer (grammar, error reporting and semantic checks)
- `symtab.h`, `symtab.c` — symbol tables (variables and labels) and semantic diagnostics
- `semantic.h`, `semantic.c` — type checking of expressions and literals
- `tests/` — test programs:
  - `test_valid.src` — a valid program
  - `test_syntax.src` — a syntax error
  - `test_grammar.src` — a grammar (structural) error
  - `test_characters.src` — illegal characters
  - `test_hex.src` — malformed hexadecimal literals
  - `test_lexical_only.src` — lexical errors in an otherwise valid program

## Build

Run these three commands in order:

```
bison -d parser.y
flex -o lex.yy.c lexer_bison.l
gcc -o compiler parser.tab.c lex.yy.c symtab.c semantic.c
```

This produces an executable named `compiler`.

## Run

The compiler reads the source program from standard input:

```
./compiler < tests/test_valid.src
```

To show the program and its output together:

```
cat tests/test_valid.src && echo "---" && ./compiler < tests/test_valid.src
```

## Expected results

The compiler exits with status 0 when there are no errors and 1 otherwise.
Every failing run ends with `Parsing finished with errors. Compilation stops here.`
(omitted from the table).

| Program                 | Expected output                                                                                                                       | Exit |
| ----------------------- | ------------------------------------------------------------------------------------------------------------------------------------- | ---- |
| `test_valid.src`        | `Parsing finished with no errors.`                                                                                                    | 0    |
| `test_syntax.src`       | `Syntax error (line 2): syntax error, unexpected SEMICOLON`                                                                           | 1    |
| `test_grammar.src`      | `Syntax error (line 3): syntax error, unexpected UINT8, expecting end of file`                                                        | 1    |
| `test_characters.src`   | `Lexical error (line 2): illegal character '@'`<br>`Syntax error (line 2): syntax error, unexpected NUM, expecting ASSIGN or SEMICOLON` | 1    |
| `test_hex.src`          | `Lexical error (line 1): malformed hexadecimal '0x1G'`<br>`Syntax error (line 1): syntax error, unexpected SEMICOLON`                  | 1    |
| `test_lexical_only.src` | `Lexical error (line 3): illegal character '$'`<br>`Lexical error (line 4): illegal character '#'`                                    | 1    |

Parsing stops at the first syntax error, so later errors in the same file (such
as line 3 of `test_characters.src` or line 2 of `test_hex.src`) are not
reported. Lexical errors print to standard output and syntax errors to standard
error; when both are redirected to the same file their order may change.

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
- Relational operators: `==` `!=` `<` `<=` `>` `>=`; both operands of a
  comparison must have the same type
- Operator precedence follows C, from lowest to highest: `|`, `^`, `&`,
  `+ -`, unary `-`
- Line comments with `//`; hexadecimal literals with `0x`
