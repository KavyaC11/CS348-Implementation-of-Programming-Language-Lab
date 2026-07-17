#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/*
  One-Pass Assembler (SIC style) with:
  - OPTAB from opcodes.txt
  - Directives: START, END, WORD, BYTE, RESW, RESB
  - Forward reference handling via fix-up list / backpatching
  - Object program: H/T/E
  - Text record packing (max 30 bytes) WITHOUT splitting an instruction/constant (3-byte units, BYTE units)
  - START operand parsed as HEX (SIC convention)
  - WORD operand parsed as DECIMAL (SIC sample convention)
  - Indexed addressing: SYMBOL,X sets x-bit (addr |= 0x8000)
*/

#define MAX_OPS     500
#define MAX_SYMS    4000
#define MAX_LINE    512
#define MAX_NAME    64
#define MAX_MEM     (1<<20)    /* 1MB memory image */
#define MAX_BLOCKS  20000      /* enough for coursework */

typedef struct {
    char mnemonic[32];
    unsigned int opcode; /* 0..255 */
} OpEntry;

typedef struct PatchNode {
    unsigned int loc;   /* address of 2-byte address field to patch */
    int indexed;        /* 1 if SYMBOL,X */
    struct PatchNode *next;
} PatchNode;

typedef struct {
    char label[MAX_NAME];
    unsigned int address;
    int defined;
    PatchNode *patches;
} SymEntry;

typedef struct {
    unsigned int addr;
    unsigned int len;   /* bytes */
} Block;

/* ---------------- Globals ---------------- */

static OpEntry OPTAB[MAX_OPS];
static int OPTAB_N = 0;

static SymEntry SYMTAB[MAX_SYMS];
static int SYMTAB_N = 0;

static unsigned char MEM[MAX_MEM];
static unsigned char USED[MAX_MEM];

static Block BLOCKS[MAX_BLOCKS];
static int BLOCK_N = 0;

/* ---------------- Utility ---------------- */

static void strtoupper(char *s) {
    for (; *s; s++) *s = (char)toupper((unsigned char)*s);
}

static void rtrim(char *s) {
    int n = (int)strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' || isspace((unsigned char)s[n-1])))
        s[--n] = '\0';
}

static int is_blank(const char *s) {
    while (*s) {
        if (!isspace((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}

static int is_comment(const char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    return (*s == '.');
}

static void mem_write_byte(unsigned int a, unsigned char v) {
    if (a >= MAX_MEM) { fprintf(stderr, "ERROR: address out of range\n"); exit(1); }
    MEM[a] = v;
    USED[a] = 1;
}

static void mem_write_u16(unsigned int a, unsigned int v16) {
    mem_write_byte(a,   (unsigned char)((v16 >> 8) & 0xFF));
    mem_write_byte(a+1, (unsigned char)(v16 & 0xFF));
}

static void mem_write_u24(unsigned int a, unsigned int v24) {
    mem_write_byte(a,   (unsigned char)((v24 >> 16) & 0xFF));
    mem_write_byte(a+1, (unsigned char)((v24 >> 8) & 0xFF));
    mem_write_byte(a+2, (unsigned char)(v24 & 0xFF));
}

static void add_block(unsigned int addr, unsigned int len) {
    if (len == 0) return;
    if (BLOCK_N >= MAX_BLOCKS) {
        fprintf(stderr, "ERROR: too many object blocks\n");
        exit(1);
    }
    BLOCKS[BLOCK_N].addr = addr;
    BLOCKS[BLOCK_N].len  = len;
    BLOCK_N++;
}

/* ---------------- OPTAB ---------------- */

static void optab_load(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { perror("opcodes"); exit(1); }

    char m[64], h[64];
    while (fscanf(f, "%63s %63s", m, h) == 2) {
        strtoupper(m);
        OPTAB[OPTAB_N].opcode = (unsigned int)strtoul(h, NULL, 16) & 0xFFu;
        strncpy(OPTAB[OPTAB_N].mnemonic, m, sizeof(OPTAB[OPTAB_N].mnemonic)-1);
        OPTAB[OPTAB_N].mnemonic[sizeof(OPTAB[OPTAB_N].mnemonic)-1] = '\0';
        OPTAB_N++;
        if (OPTAB_N >= MAX_OPS) break;
    }
    fclose(f);
}

static int optab_find(const char *mn, unsigned int *op) {
    for (int i = 0; i < OPTAB_N; i++) {
        if (strcmp(OPTAB[i].mnemonic, mn) == 0) {
            *op = OPTAB[i].opcode;
            return 1;
        }
    }
    return 0;
}

static int is_directive(const char *op) {
    return (!strcmp(op,"START") ||
            !strcmp(op,"END")   ||
            !strcmp(op,"WORD")  ||
            !strcmp(op,"BYTE")  ||
            !strcmp(op,"RESW")  ||
            !strcmp(op,"RESB"));
}

static int is_opcode_or_dir(const char *tok) {
    unsigned int tmp;
    if (is_directive(tok)) return 1;
    if (optab_find(tok, &tmp)) return 1;
    return 0;
}

/* ---------------- Parser (label optional) ----------------
   Determines label-vs-opcode by checking OPTAB/directives (SIC format).
*/
static void parse_line(const char *line_in, char *label, char *opcode, char *operand) {
    label[0] = opcode[0] = operand[0] = '\0';

    char line[MAX_LINE];
    strncpy(line, line_in, sizeof(line)-1);
    line[sizeof(line)-1] = '\0';

    char *save = NULL;
    char *t1 = strtok_r(line, " \t", &save);
    if (!t1) return;
    char *t2 = strtok_r(NULL, " \t", &save);
    char *t3 = strtok_r(NULL, " \t", &save);

    char a[MAX_NAME], b[MAX_NAME], c[MAX_NAME];
    strncpy(a, t1, sizeof(a)-1); a[sizeof(a)-1] = '\0'; strtoupper(a);
    if (t2) { strncpy(b, t2, sizeof(b)-1); b[sizeof(b)-1] = '\0'; strtoupper(b); } else b[0] = '\0';
    if (t3) { strncpy(c, t3, sizeof(c)-1); c[sizeof(c)-1] = '\0'; strtoupper(c); } else c[0] = '\0';

    if (is_opcode_or_dir(a)) {
        /* no label */
        strcpy(opcode, a);
        if (b[0]) strcpy(operand, b);
    } else {
        /* label present */
        strcpy(label, a);
        if (b[0]) strcpy(opcode, b);
        if (c[0]) strcpy(operand, c);
    }
}

/* ---------------- SYMTAB + Backpatching ---------------- */

static SymEntry* sym_find(const char *label) {
    for (int i = 0; i < SYMTAB_N; i++) {
        if (strcmp(SYMTAB[i].label, label) == 0) return &SYMTAB[i];
    }
    return NULL;
}

static SymEntry* sym_get_or_create(const char *label) {
    SymEntry *e = sym_find(label);
    if (e) return e;

    if (SYMTAB_N >= MAX_SYMS) { fprintf(stderr, "ERROR: SYMTAB overflow\n"); exit(1); }
    SymEntry *n = &SYMTAB[SYMTAB_N++];
    strncpy(n->label, label, sizeof(n->label)-1);
    n->label[sizeof(n->label)-1] = '\0';
    n->address = 0;
    n->defined = 0;
    n->patches = NULL;
    return n;
}

static void add_patch(SymEntry *sym, unsigned int loc, int indexed) {
    PatchNode *p = (PatchNode*)malloc(sizeof(PatchNode));
    if (!p) { fprintf(stderr, "ERROR: malloc failed\n"); exit(1); }
    p->loc = loc;
    p->indexed = indexed;
    p->next = sym->patches;
    sym->patches = p;
}

static void define_symbol(SymEntry *sym, unsigned int addr) {
    sym->address = addr;
    sym->defined = 1;

    PatchNode *p = sym->patches;
    while (p) {
        unsigned int v = addr;
        if (p->indexed) v |= 0x8000u;
        mem_write_u16(p->loc, v);

        PatchNode *old = p;
        p = p->next;
        free(old);
    }
    sym->patches = NULL;
}

/* ---------------- BYTE helper ---------------- */

static int emit_byte_operand(unsigned int loc, const char *operand) {
    /* BYTE C'EOF' or BYTE X'F1' */
    size_t n = strlen(operand);
    if (n < 3) return 0;

    if (operand[0] == 'C' && operand[1] == '\'') {
        const char *s = operand + 2;
        const char *end = strrchr(operand, '\'');
        if (!end || end <= s) return 0;
        int len = (int)(end - s);
        for (int i = 0; i < len; i++) mem_write_byte(loc + (unsigned)i, (unsigned char)s[i]);
        return len;
    }
    if (operand[0] == 'X' && operand[1] == '\'') {
        const char *s = operand + 2;
        const char *end = strrchr(operand, '\'');
        if (!end || end <= s) return 0;
        int hexlen = (int)(end - s);
        if (hexlen % 2 != 0) return 0;
        int outlen = hexlen / 2;
        for (int i = 0; i < outlen; i++) {
            char pair[3] = { s[2*i], s[2*i+1], '\0' };
            unsigned int v = (unsigned int)strtoul(pair, NULL, 16);
            mem_write_byte(loc + (unsigned)i, (unsigned char)v);
        }
        return outlen;
    }
    return 0;
}

/* ---------------- Write SYMTAB ---------------- */

static void write_symtab(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) { perror("symtab"); exit(1); }
    for (int i = 0; i < SYMTAB_N; i++) {
        if (SYMTAB[i].defined) fprintf(f, "%-10s %04X\n", SYMTAB[i].label, SYMTAB[i].address);
    }
    fclose(f);
}

/* ---------------- Write Object using BLOCKS (no splitting units) ---------------- */

static void flush_text(FILE *out, unsigned int start, unsigned int len, const char *hex) {
    if (len == 0) return;
    fprintf(out, "T%06X%02X%s\n", start, len, hex);
}

static void write_object(const char *path, const char *progname,
                         unsigned int start, unsigned int proglen,
                         unsigned int exec_start) {
    FILE *out = fopen(path, "w");
    if (!out) { perror("output.obj"); exit(1); }

    char name6[7] = "      ";
    for (int i = 0; i < 6 && progname[i]; i++) name6[i] = progname[i];
    fprintf(out, "H%-6s%06X%06X\n", name6, start, proglen);

    unsigned int cur_start = 0;
    unsigned int cur_len = 0;          /* bytes */
    char hexbuf[4096];
    hexbuf[0] = '\0';

    unsigned int prev_end = 0;

    for (int bi = 0; bi < BLOCK_N; bi++) {
        unsigned int a = BLOCKS[bi].addr;
        unsigned int l = BLOCKS[bi].len;

        /* If gap (e.g., after RESB/RESW), flush and start new */
        if (cur_len > 0) {
            if (a != prev_end) {
                flush_text(out, cur_start, cur_len, hexbuf);
                cur_len = 0;
                hexbuf[0] = '\0';
            }
        }

        /* If this block doesn't fit, flush and start new */
        if (cur_len == 0) {
            cur_start = a;
        } else if (cur_len + l > 30) {
            flush_text(out, cur_start, cur_len, hexbuf);
            cur_len = 0;
            hexbuf[0] = '\0';
            cur_start = a;
        }

        /* Append this block bytes */
        for (unsigned int k = 0; k < l; k++) {
            unsigned int addr = a + k;
            unsigned char b = (addr < MAX_MEM) ? MEM[addr] : 0;
            char tmp[3];
            snprintf(tmp, sizeof(tmp), "%02X", (unsigned)b);
            strncat(hexbuf, tmp, sizeof(hexbuf) - strlen(hexbuf) - 1);
        }
        cur_len += l;
        prev_end = a + l;
    }

    flush_text(out, cur_start, cur_len, hexbuf);

    fprintf(out, "E%06X\n", exec_start);
    fclose(out);
}

/* ---------------- One-Pass Assemble ---------------- */

static void one_pass_assemble(const char *src_path) {
    FILE *in = fopen(src_path, "r");
    if (!in) { perror("input"); exit(1); }

    memset(MEM, 0, sizeof(MEM));
    memset(USED, 0, sizeof(USED));
    SYMTAB_N = 0;
    BLOCK_N = 0;

    char line[MAX_LINE];
    char label[MAX_NAME], opcode[MAX_NAME], operand[MAX_NAME];

    char progname[MAX_NAME] = "NONAME";
    unsigned int start = 0;
    unsigned int LOCCTR = 0;
    unsigned int exec_start = 0;
    int seen_start = 0;
    int seen_end = 0;

    while (fgets(line, sizeof(line), in)) {
        rtrim(line);
        if (is_blank(line) || is_comment(line)) continue;

        parse_line(line, label, opcode, operand);
        if (opcode[0] == '\0') continue;

        if (!strcmp(opcode, "START")) {
            if (seen_start) { fprintf(stderr, "ERROR: multiple START\n"); exit(1); }
            seen_start = 1;

            if (label[0]) strncpy(progname, label, sizeof(progname)-1);
            progname[sizeof(progname)-1] = '\0';

            /* SIC convention: START operand is HEX address */
            start = (operand[0] ? (unsigned int)strtoul(operand, NULL, 16) : 0u);
            LOCCTR = start;
            exec_start = start;
            continue;
        }

        /* define label */
        if (label[0]) {
            SymEntry *sym = sym_get_or_create(label);
            if (sym->defined) { fprintf(stderr, "ERROR: duplicate symbol: %s\n", label); exit(1); }
            define_symbol(sym, LOCCTR);
        }

        if (!strcmp(opcode, "END")) {
            seen_end = 1;
            if (operand[0]) {
                SymEntry *s = sym_find(operand);
                if (s && s->defined) exec_start = s->address;
            }
            break;
        }

        /* directives */
        if (!strcmp(opcode, "WORD")) {
            /* SIC sample convention: WORD operand is DECIMAL */
            unsigned int v = (operand[0] ? (unsigned int)strtoul(operand, NULL, 10) : 0u);
            mem_write_u24(LOCCTR, v & 0xFFFFFFu);
            add_block(LOCCTR, 3);
            LOCCTR += 3;
            continue;
        }

        if (!strcmp(opcode, "BYTE")) {
            int len = emit_byte_operand(LOCCTR, operand);
            if (len <= 0) { fprintf(stderr, "ERROR: invalid BYTE operand: %s\n", operand); exit(1); }
            add_block(LOCCTR, (unsigned)len);
            LOCCTR += (unsigned)len;
            continue;
        }

        if (!strcmp(opcode, "RESW")) {
            unsigned int n = (operand[0] ? (unsigned int)atoi(operand) : 0u);
            LOCCTR += 3U * n;
            continue;
        }

        if (!strcmp(opcode, "RESB")) {
            unsigned int n = (operand[0] ? (unsigned int)atoi(operand) : 0u);
            LOCCTR += n;
            continue;
        }

        /* instruction */
        unsigned int op;
        if (!optab_find(opcode, &op)) {
            fprintf(stderr, "ERROR: invalid opcode/directive: %s\n", opcode);
            exit(1);
        }

        mem_write_byte(LOCCTR, (unsigned char)op);

        if (!strcmp(opcode, "RSUB")) {
            mem_write_u16(LOCCTR + 1, 0x0000);
            add_block(LOCCTR, 3);
            LOCCTR += 3;
            continue;
        }

        if (operand[0] == '\0') {
            fprintf(stderr, "ERROR: missing operand for %s\n", opcode);
            exit(1);
        }

        int indexed = 0;
        char symname[MAX_NAME];
        strncpy(symname, operand, sizeof(symname)-1);
        symname[sizeof(symname)-1] = '\0';

        char *comma = strchr(symname, ',');
        if (comma) {
            *comma = '\0';
            char *rest = comma + 1;
            strtoupper(rest);
            if (!strcmp(rest, "X")) indexed = 1;
        }
        strtoupper(symname);

        SymEntry *sym = sym_get_or_create(symname);

        if (sym->defined) {
            unsigned int addr = sym->address | (indexed ? 0x8000u : 0u);
            mem_write_u16(LOCCTR + 1, addr);
        } else {
            /* forward reference */
            mem_write_u16(LOCCTR + 1, indexed ? 0x8000u : 0x0000u);
            add_patch(sym, LOCCTR + 1, indexed);
        }

        add_block(LOCCTR, 3);
        LOCCTR += 3;
    }

    fclose(in);

    if (!seen_start) { start = 0; exec_start = 0; }
    if (!seen_end) { fprintf(stderr, "ERROR: missing END\n"); exit(1); }

    /* unresolved forward references? */
    for (int i = 0; i < SYMTAB_N; i++) {
        if (!SYMTAB[i].defined && SYMTAB[i].patches != NULL) {
            fprintf(stderr, "ERROR: unresolved forward reference: %s\n", SYMTAB[i].label);
            exit(1);
        }
    }

    unsigned int proglen = (LOCCTR >= start) ? (LOCCTR - start) : 0;

    write_symtab("symtab.txt");
    write_object("output.obj", progname, start, proglen, exec_start);

    printf("DONE.\nSYMTAB : symtab.txt\nOBJECT : output.obj\n");
}

/* ---------------- main ---------------- */

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s opcodes.txt input.asm\n", argv[0]);
        return 1;
    }
    optab_load(argv[1]);
    one_pass_assemble(argv[2]);
    return 0;
}
