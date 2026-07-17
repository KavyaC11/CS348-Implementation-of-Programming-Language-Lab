# Assignment 3 – nanoC Lexer (Flex)

**Name:** Kavya Choudhary  
**Roll Number:** 230101052

Flex-based lexical analyzer for **nanoC** (Assignment 3). Tokenizes a `.nc` source file, writes tokens with line numbers, builds an identifier symbol table, and reports lexical errors on stderr.

## Files

| File | Role |
|---|---|
| `a3_230101052.l` | Flex specification |
| `makefile` | Build / run / clean |
| `a3_230101052_test.nc` | Test input covering lexical rules |
| `a3_230101052_token.txt` | Token stream (produced on run) |
| `a3_230101052_st.txt` | Symbol table (produced on run) |
| `Assignment3.pdf` | Assignment sheet |
| `README.md` | This file |

---

## Build and Run

Using the makefile (binary name is `lexer`):

```bash
make          # flex a3_230101052.l && gcc -o lexer lex.yy.c -lfl
make run      # ./lexer a3_230101052_test.nc
make clean    # removes lex.yy.c, lexer, token and st output files
```

Manual equivalent:

```bash
flex a3_230101052.l
gcc -o lexer lex.yy.c -lfl
./lexer a3_230101052_test.nc
```

You can pass any nanoC source as the argument:

```bash
./lexer path/to/file.nc
```

If no argument is given, the lexer reads from **stdin**.

### Console message after a successful run

```text
Tokenization complete.
  Tokens  -> a3_roll_token.txt
  Symbols -> a3_roll_st.txt
```

(The actual files written are hard-coded as `a3_230101052_token.txt` and `a3_230101052_st.txt`.)

---

## Output Formats

### Tokens (`a3_230101052_token.txt`)

Examples produced by this lexer:

```text
<KEYWORD, int, line 13>
<IDENTIFIER, main, line 13>
<PUNCTUATOR, (, line 13>
<INTEGER_CONSTANT, 0, line 42>
<FLOAT_CONSTANT, 3.14, line 50>
<CHAR_CONSTANT, 'a', line 55>
<STRING_LITERAL, "hello", line 60>
<COMMENT, line 7>
<ERROR, @, line 120>
```

### Symbol table (`a3_230101052_st.txt`)

```text
Index  Identifier                        First Line
-----  ----------                        ----------
0      main                              13
1      a                                 15
...
```

Only **identifiers** are stored (keywords are not). First occurrence line is recorded; later uses are not re-inserted.

---

## What is Recognized

As implemented in `a3_230101052.l`:

- **Keywords (21):** `break`, `case`, `char`, `continue`, `default`, `do`, `double`, `else`, `float`, `for`, `if`, `int`, `long`, `return`, `short`, `signed`, `static`, `unsigned`, `void`, `while`, `Bool`
- **Identifiers:** letter/`_` followed by letters/digits/`_`
- **Integer constants:** `0` or nonzero digit followed by digits (no leading-zero form other than `0`)
- **Float constants:** fractional forms such as `3.14`, `.5`, `3.`
- **Character constants** with escapes: `\' \" \? \\ \a \b \f \n \r \t \v`
- **String literals** with the same escapes
- **Punctuators:** longest match first (`<<=`, `...`, `->`, `++`, … down to single-character operators including `#`)
- **Comments:** `/* ... */` (non-nesting) and `// ...` (to end of line) — both emit a `<COMMENT, line N>` token

### Errors (stderr + token file)

- Unterminated character constant / string literal → message on stderr with line number
- Unknown character → `Error: Unknown character '...' at line N` and an `<ERROR, ...>` token; scanning continues

Line numbers use Flex `%option yylineno`.
