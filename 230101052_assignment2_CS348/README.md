# Assignment 2 – SIC One-Pass / Two-Pass Assembler

**Name:** Kavya Choudhary  
**Roll Number:** 230101052

Implements Q1 (two-pass, required) and Q2 (one-pass, optional/bonus) from Assignment 2: SIC-style assemblers in C that load an opcode table and produce H/T/E object records.

## Files

| File | Role |
|---|---|
| `230101052_twopass.c` | Two-pass assembler (Pass 1 + Pass 2) |
| `230101052_onepass.c` | One-pass assembler with forward-reference backpatching |
| `opcodes.txt` | OPTAB (mnemonic → opcode hex) |
| `sample_input.txt` | Sample SIC assembly source |
| `sample_intermediate.txt` | Sample intermediate file (for reference) |
| `sample_output.txt` | Sample object program (for reference) |
| `Assignment 2.pdf` | Assignment sheet |
| `README.md` | This file |

---

## Two-Pass Assembler (`230101052_twopass.c`)

### Behaviour

**Pass 1** (`pass1`):
- Reads the source line by line
- Assigns addresses with `LOCCTR`
- Inserts labels into SYMTAB
- Handles directives `START`, `END`, `WORD`, `BYTE`, `RESW`, `RESB`
- Writes `intermediate.txt` and `symtab.txt`
- Computes program length

**Pass 2** (`pass2`):
- Reads `intermediate.txt`
- Looks up opcodes in OPTAB and addresses in SYMTAB
- Supports indexed addressing `SYMBOL,X` (sets x-bit)
- Emits object file `output.obj` with Header / Text / End records

### Command-line arguments

```text
./230101052_twopass [opcodes.txt] [source.asm]
```

If arguments are omitted, defaults are:
- OPTAB → `opcodes.txt`
- source → `sample_input.txt`

### Compile and run

```bash
gcc 230101052_twopass.c -o 230101052_twopass
./230101052_twopass opcodes.txt sample_input.txt
```

### Console output on success

```text
DONE.
INTERMEDIATE: intermediate.txt
SYMTAB       : symtab.txt
OBJECT       : output.obj
```

### Files generated

| File | Contents |
|---|---|
| `intermediate.txt` | Address + label/opcode/operand fields from Pass 1 |
| `symtab.txt` | Symbol → address |
| `output.obj` | H/T/E object program |

---

## One-Pass Assembler (`230101052_onepass.c`)

### Behaviour

- Single scan of the source
- Builds SYMTAB; undefined forward references are recorded on a patch list
- When a label is defined, pending address fields are backpatched
- Object code is written into an in-memory image, then flushed as H/T/E records
- Text records are packed to at most 30 bytes without splitting a 3-byte instruction/constant unit
- `START` operand treated as **hex**; `WORD` operand as **decimal**
- Indexed addressing: `SYMBOL,X` → address `|= 0x8000`

### Command-line arguments (required)

```text
./230101052_onepass opcodes.txt input.asm
```

If fewer than 2 arguments are given, the program prints usage and exits:

```text
Usage: ./230101052_onepass opcodes.txt input.asm
```

### Compile and run

```bash
gcc 230101052_onepass.c -o 230101052_onepass
./230101052_onepass opcodes.txt sample_input.txt
```

### Console output on success

```text
DONE.
SYMTAB : symtab.txt
OBJECT : output.obj
```

### Files generated

| File | Contents |
|---|---|
| `symtab.txt` | Defined symbols and addresses |
| `output.obj` | H/T/E object program |

(No intermediate file — one-pass writes object code directly.)

### Errors reported (examples)

- Duplicate symbol
- Unresolved forward reference
- Missing `END`
- Invalid opcode / directive
- Invalid `BYTE` operand

---

## Supported directives / addressing (both programs)

- Directives: `START`, `END`, `WORD`, `BYTE`, `RESW`, `RESB`
- Indexed addressing: `SYMBOL,X`
- Comments: lines starting with `.` (after optional spaces)
- Standard 3-byte SIC instruction format where applicable
