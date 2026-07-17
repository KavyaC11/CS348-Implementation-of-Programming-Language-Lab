# Assignment 4 – nanoC Parser (Flex + Yacc/Bison)

**Name:** Kavya Choudhary  
**Roll Number:** 230101052

Syntax analyzer for **nanoC** using Flex (tokens) and Yacc/Bison (phrase-structure grammar). The parser reads a nanoC program from **stdin** and reports whether parsing succeeded.

## Files

| File | Role |
|---|---|
| `a4_230101052.l` | Flex lexer — returns token codes for the parser |
| `a4_230101052.y` | Yacc grammar for nanoC (`%start translation_unit`) |
| `a4_230101052_test.nc` | Test program exercising grammar constructs |
| `Makefile` | Builds `a.out` and provides `run` / `clean` |
| `Assignment4.pdf` | Assignment sheet |
| `README.md` | This file |

---

## Build and Run

### Using Makefile

```bash
make          # yacc -d, flex, then gcc → a.out
make run      # ./a.out < a4_230101052_test.nc
make clean    # remove lex.yy.c, y.tab.c, y.tab.h, a.out
```

### Manual (same as assignment sheet / Makefile)

```bash
yacc -d a4_230101052.y
flex a4_230101052.l
gcc lex.yy.c y.tab.c -o a.out
./a.out < a4_230101052_test.nc
```

Input **must** be redirected from a file (or typed on stdin). `main` does not take a filename argument.

### Expected output

On success (`yyparse() == 0`):

```text
Parsing successful.
```

On failure:

```text
Parse error: <message>
Parsing failed.
```

(`yyerror` prints `Parse error: ...` to stderr.)

---

## How the Pieces Connect

1. **`a4_230101052.y`** declares tokens (`IDENTIFIER`, `CONSTANT`, keywords, operators, …) and the grammar. Yacc generates `y.tab.h` / `y.tab.c`.
2. **`a4_230101052.l`** `#include`s `y.tab.h` and `return`s those token codes (comments and whitespace are skipped).
3. **`main` in the `.y` file** calls `yyparse()` and prints success/failure.

Lexer details matching this code:
- Keywords include types, control-flow, and both `Bool` / `_Bool` (both return `BOOL`)
- Integer constants allow hex form `0x...` as well as decimal
- Floats allow fractional and optional exponent forms
- Single-character operators fall through via `return yytext[0]`
- `%option noyywrap` (no `yywrap` needed)

Parser details matching this code:
- Start symbol: `translation_unit`
- Optional constructs are modelled with `_opt`-style nonterminals where needed
- Dangling-else handled with `%nonassoc LOWER_THAN_ELSE` / `%nonassoc ELSE`

---

## Test File

`a4_230101052_test.nc` is a valid nanoC program (includes `main` and a mix of declarations, expressions, and control structures) used to exercise the grammar via `make run`.
