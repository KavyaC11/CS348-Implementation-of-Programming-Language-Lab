# Assignment 1 – x86 Assembly (SET A / SET B)

**Name:** Kavya Choudhary  
**Roll Number:** 230101052

## Questions Attempted

| File | Set / Question | Problem |
|---|---|---|
| `230101052_seta.asm` | SET A – Q1 | Search a character in a document; print found flag and iteration count |
| `230101052_setb.asm` | SET B – Q9 | Count words, vowels, and consonants in a document |
| `230101052_setb2.asm` | SET B – Q6 | Transpose an N×N matrix |

## Environment

- Linux / WSL
- NASM, 32-bit (`elf32`)
- Only Linux system calls via `int 0x80` (no libc)

## Files

| File | Role |
|---|---|
| `230101052_seta.asm` | SET A Q1 source |
| `230101052_setb.asm` | SET B Q9 source |
| `230101052_setb2.asm` | SET B Q6 source |
| `input_230101052.txt` | Sample document for Q1 / Q9 |
| `Assignment 1_SET A.pdf` | Assignment sheet |
| `Assignment 1_SET B.pdf` | Assignment sheet |
| `readme.md` | This file |

---

## How to Build (common for all three)

```bash
nasm -f elf32 <file>.asm -o <file>.o
ld -m elf_i386 <file>.o -o <file>
./<file>
```

---

## SET A – Q1: Character Search (`230101052_seta.asm`)

Reads one line from stdin: filename, then the character to search. Opens the file, scans bytes in 1024-byte chunks, and stops at the first match (or EOF).

**Input (stdin):**
```text
<input_file> <character>
```

**Output (stdout):**
```text
<found> <iterations>
```

- `found` = `1` if the byte appears in the file, else `0`
- `iterations` = number of bytes examined until match or EOF

**Build and run:**
```bash
nasm -f elf32 230101052_seta.asm -o 230101052_seta.o
ld -m elf_i386 230101052_seta.o -o 230101052_seta
./230101052_seta
```

Then type (example):
```text
input_230101052.txt W
```

**Notes from the code:**
- Filename cannot contain spaces (parsing stops at space/tab)
- Target is a single byte (any printable/special character)
- Bad input / failed open still prints `0 0` (or `0` with iterations already counted only if open succeeded)

---

## SET B – Q9: Words, Vowels, Consonants (`230101052_setb.asm`)

Reads a filename from stdin, opens the file, and counts:

- **words** – runs of alphabetic characters (`A–Z`, `a–z`)
- **vowels** – `A E I O U a e i o u`
- **consonants** – alphabetic letters that are not vowels

Digits and symbols end a word (e.g. `12345` is not a word).

**Input (stdin):**
```text
<input_file>
```

**Output (stdout):**
```text
<words> <vowels> <consonants>
```

**Build and run:**
```bash
nasm -f elf32 230101052_setb.asm -o 230101052_setb.o
ld -m elf_i386 230101052_setb.o -o 230101052_setb
./230101052_setb
```

Then type (example):
```text
input_230101052.txt
```

---

## SET B – Q6: Matrix Transpose (`230101052_setb2.asm`)

Reads all input from stdin in one `sys_read`, parses `N`, then `N*N` single-digit elements, computes the transpose into a second array, and prints it.

**Input (stdin):**
```text
N e11 e12 ... eNN
```

Example:
```text
3 1 2 3 4 5 6 7 8 9
```

**Output (stdout)** – transposed matrix, one row per line, digits separated by spaces:
```text
1 4 7
2 5 8
3 6 9
```

**Build and run:**
```bash
nasm -f elf32 230101052_setb2.asm -o 230101052_setb2.o
ld -m elf_i386 230101052_setb2.o -o 230101052_setb2
./230101052_setb2
```

**Assumptions matching this implementation:**
- `N` is a single digit (`1–9`); storage is `mat`/`trans` of size 81 (max 9×9)
- Matrix elements are single digits `0–9`
- Non-digit characters in the input stream are skipped while collecting elements
