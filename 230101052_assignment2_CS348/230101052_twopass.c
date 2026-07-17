#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_OPS 500
#define MAX_SYMS 2000
#define MAX_LINE 512
#define LBL_LEN 32
#define OPC_LEN 32
#define OPR_LEN 128

typedef struct
{
    char mnem[OPC_LEN];
    unsigned int op;
} OpEntry;
typedef struct
{
    char sym[LBL_LEN];
    unsigned int addr;
} SymEntry;

static OpEntry OPTAB[MAX_OPS];
static int OPTAB_N = 0;

static SymEntry SYMTAB[MAX_SYMS];
static int SYMTAB_N = 0;

/* ---------- small utils ---------- */

static void rtrim(char *s)
{
    int n = (int)strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || isspace((unsigned char)s[n - 1])))
        s[--n] = '\0';
}
static void ltrim(char *s)
{
    int i = 0;
    while (s[i] && isspace((unsigned char)s[i]))
        i++;
    if (i)
        memmove(s, s + i, strlen(s + i) + 1);
}
static void upper(char *s)
{
    for (; *s; s++)
        *s = (char)toupper((unsigned char)*s);
}
static int is_comment_or_blank(const char *s)
{
    while (*s && isspace((unsigned char)*s))
        s++;
    return (*s == '\0' || *s == '.');
}
static int is_hex4(const char *s)
{
    if (!s)
        return 0;
    for (int i = 0; i < 4; i++)
        if (!isxdigit((unsigned char)s[i]))
            return 0;
    return s[4] == '\0';
}

/* ---------- OPTAB ---------- */

static void optab_load(const char *file)
{
    FILE *f = fopen(file, "r");
    if (!f)
    {
        fprintf(stderr, "ERROR: cannot open %s\n", file);
        exit(1);
    }
    OPTAB_N = 0;
    char m[OPC_LEN], h[16];
    while (fscanf(f, "%31s %15s", m, h) == 2)
    {
        upper(m);
        OPTAB[OPTAB_N].op = (unsigned int)strtoul(h, NULL, 16) & 0xFFu;
        strcpy(OPTAB[OPTAB_N].mnem, m);
        if (++OPTAB_N >= MAX_OPS)
            break;
    }
    fclose(f);
}
static int optab_find(const char *m, unsigned int *out)
{
    for (int i = 0; i < OPTAB_N; i++)
    {
        if (strcmp(OPTAB[i].mnem, m) == 0)
        {
            if (out)
                *out = OPTAB[i].op;
            return 1;
        }
    }
    return 0;
}
static int is_dir(const char *op)
{
    return !strcmp(op, "START") || !strcmp(op, "END") || !strcmp(op, "WORD") ||
           !strcmp(op, "BYTE") || !strcmp(op, "RESW") || !strcmp(op, "RESB");
}

/* ---------- SYMTAB ---------- */

static int sym_find(const char *s, unsigned int *addr)
{
    for (int i = 0; i < SYMTAB_N; i++)
    {
        if (strcmp(SYMTAB[i].sym, s) == 0)
        {
            if (addr)
                *addr = SYMTAB[i].addr;
            return 1;
        }
    }
    return 0;
}
static void sym_add(const char *s, unsigned int addr)
{
    if (SYMTAB_N >= MAX_SYMS)
    {
        fprintf(stderr, "ERROR: SYMTAB overflow\n");
        exit(1);
    }
    if (sym_find(s, NULL))
    {
        fprintf(stderr, "ERROR: duplicate symbol: %s\n", s);
        exit(1);
    }
    strncpy(SYMTAB[SYMTAB_N].sym, s, LBL_LEN - 1);
    SYMTAB[SYMTAB_N].sym[LBL_LEN - 1] = '\0';
    SYMTAB[SYMTAB_N].addr = addr;
    SYMTAB_N++;
}

/* ---------- parse line (SIC format) ---------- */
/* Either:  LABEL OPC OPER  OR  OPC OPER  OR  OPC */
static void parse_line(const char *in, char *label, char *opc, char *opr)
{
    label[0] = opc[0] = opr[0] = '\0';
    char line[MAX_LINE];
    strncpy(line, in, sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
    rtrim(line);
    ltrim(line);
    if (line[0] == '\0' || line[0] == '.')
        return;

    char a[OPC_LEN] = {0}, b[OPC_LEN] = {0}, c[OPR_LEN] = {0};
    int n = sscanf(line, "%31s %31s %127s", a, b, c);
    upper(a);
    upper(b);
    upper(c);

    unsigned int dummy;
    if (optab_find(a, &dummy) || is_dir(a))
    {
        strcpy(opc, a);
        if (n >= 2)
            strcpy(opr, b);
    }
    else
    {
        strcpy(label, a);
        if (n >= 2)
            strcpy(opc, b);
        if (n >= 3)
            strcpy(opr, c);
    }
}

/* ---------- BYTE helpers ---------- */

static int byte_len(const char *opr)
{
    if (!opr || !opr[0])
        return 0;
    if (opr[0] == 'C' && opr[1] == '\'')
    {
        const char *e = strchr(opr + 2, '\'');
        if (!e)
            return 0;
        return (int)(e - (opr + 2));
    }
    if (opr[0] == 'X' && opr[1] == '\'')
    {
        const char *e = strchr(opr + 2, '\'');
        if (!e)
            return 0;
        int nhex = (int)(e - (opr + 2));
        return nhex / 2;
    }
    return 0;
}
static void byte_hex(const char *opr, char *out, size_t outsz)
{
    out[0] = '\0';
    if (opr[0] == 'C' && opr[1] == '\'')
    {
        const char *p = opr + 2;
        const char *e = strchr(p, '\'');
        if (!e)
            return;
        size_t k = 0;
        while (p < e && k + 2 < outsz)
        {
            snprintf(out + k, outsz - k, "%02X", (unsigned)(unsigned char)(*p));
            k += 2;
            p++;
        }
        out[k] = '\0';
    }
    else if (opr[0] == 'X' && opr[1] == '\'')
    {
        const char *p = opr + 2;
        const char *e = strchr(p, '\'');
        if (!e)
            return;
        size_t n = (size_t)(e - p);
        if (n >= outsz)
            n = outsz - 1;
        for (size_t i = 0; i < n; i++)
            out[i] = (char)toupper((unsigned char)p[i]);
        out[n] = '\0';
    }
}

/* ---------- intermediate printing ---------- */

static void inter_print(FILE *f, unsigned int addr, const char *lbl, const char *opc, const char *opr)
{
    if (opr && opr[0])
        fprintf(f, "%04X %-8s %-8s %s\n", addr, lbl, opc, opr);
    else
        fprintf(f, "%04X %-8s %-8s\n", addr, lbl, opc);
}

/* ================= PASS 1 ================= */

static void pass1(const char *src, const char *inter_path, const char *sym_path,
                  char *progname, unsigned int *start_out, unsigned int *len_out, unsigned int *exec_out)
{
    FILE *in = fopen(src, "r");
    FILE *inter = fopen(inter_path, "w");
    if (!in || !inter)
    {
        fprintf(stderr, "ERROR: cannot open input/intermediate\n");
        exit(1);
    }

    SYMTAB_N = 0;
    strcpy(progname, "NONAME");

    char line[MAX_LINE];
    unsigned int LOCCTR = 0, start = 0, exec = 0;
    int started = 0;

    while (fgets(line, sizeof(line), in))
    {
        rtrim(line);

        if (is_comment_or_blank(line))
        {
            char tmp[MAX_LINE];
            strncpy(tmp, line, sizeof(tmp) - 1);
            tmp[sizeof(tmp) - 1] = '\0';
            ltrim(tmp);
            fprintf(inter, "     %s\n", tmp);
            continue;
        }

        char lbl[LBL_LEN], opc[OPC_LEN], opr[OPR_LEN];
        parse_line(line, lbl, opc, opr);
        if (!opc[0])
            continue;

        if (!started)
        {
            started = 1;
            if (!strcmp(opc, "START"))
            {
                if (lbl[0])
                {
                    strncpy(progname, lbl, 6);
                    progname[6] = '\0';
                }
                start = (unsigned int)strtoul(opr, NULL, 16); /* START is HEX */
                LOCCTR = start;
                exec = start;
                inter_print(inter, LOCCTR, lbl, opc, opr);
                continue;
            }
            start = 0;
            LOCCTR = 0;
            exec = 0;
        }

        if (!strcmp(opc, "END"))
        {
            if (opr[0])
            {
                unsigned int a;
                if (sym_find(opr, &a))
                    exec = a;
            }
            inter_print(inter, LOCCTR, lbl, opc, opr); /* END with LOCCTR (matches sample) */
            break;
        }

        if (lbl[0])
            sym_add(lbl, LOCCTR);

        inter_print(inter, LOCCTR, lbl, opc, opr);

        unsigned int opv;
        if (optab_find(opc, &opv))
            LOCCTR += 3;
        else if (!strcmp(opc, "WORD"))
            LOCCTR += 3;
        else if (!strcmp(opc, "RESW"))
            LOCCTR += 3U * (unsigned)atoi(opr);
        else if (!strcmp(opc, "RESB"))
            LOCCTR += (unsigned)atoi(opr);
        else if (!strcmp(opc, "BYTE"))
            LOCCTR += (unsigned)byte_len(opr);
        else
        {
            fprintf(stderr, "ERROR: invalid opcode in PASS1: %s\n", opc);
            exit(1);
        }
    }

    fclose(in);
    fclose(inter);

    unsigned int len = LOCCTR - start;

    FILE *sf = fopen(sym_path, "w");
    if (!sf)
    {
        fprintf(stderr, "ERROR: cannot open symtab file\n");
        exit(1);
    }
    for (int i = 0; i < SYMTAB_N; i++)
        fprintf(sf, "%-10s %04X\n", SYMTAB[i].sym, SYMTAB[i].addr);
    fclose(sf);

    *start_out = start;
    *len_out = len;
    *exec_out = exec;
}

/* ================= PASS 2 ================= */

static void text_flush(FILE *obj, unsigned int st, unsigned int nbytes, const char *hex)
{
    if (nbytes)
        fprintf(obj, "T%06X%02X%s\n", st, nbytes, hex);
}

static void pass2(const char *inter_path, const char *obj_path,
                  const char *progname, unsigned int start, unsigned int len, unsigned int exec)
{
    FILE *in = fopen(inter_path, "r");
    FILE *obj = fopen(obj_path, "w");
    if (!in || !obj)
    {
        fprintf(stderr, "ERROR: cannot open intermediate/object\n");
        exit(1);
    }

    char name6[7] = "      ";
    for (int i = 0; i < 6 && progname[i]; i++)
        name6[i] = progname[i];
    fprintf(obj, "H%-6s%06X%06X\n", name6, start, len);

    unsigned int t_start = 0, t_len = 0;
    char t_hex[4096];
    t_hex[0] = '\0';

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), in))
    {
        rtrim(line);
        if (line[0] == '\0')
            continue;
        if (is_comment_or_blank(line))
            continue;

        /* intermediate always starts with 4 hex address */
        char addr4[8] = {0};
        if (sscanf(line, "%4s", addr4) != 1)
            continue;
        if (!is_hex4(addr4))
            continue;
        unsigned int addr = (unsigned int)strtoul(addr4, NULL, 16);

        /* parse rest of line after address */
        char *rest = line + 4;
        char lbl[LBL_LEN], opc[OPC_LEN], opr[OPR_LEN];
        parse_line(rest, lbl, opc, opr);
        if (!opc[0])
            continue;

        if (!strcmp(opc, "START"))
            continue;

        if (!strcmp(opc, "END"))
        {
            text_flush(obj, t_start, t_len, t_hex);
            break;
        }

        char objcode[512];
        objcode[0] = '\0';
        unsigned int objbytes = 0;

        unsigned int opv;
        if (optab_find(opc, &opv))
        {
            unsigned int a = 0;
            int indexed = 0;

            if (!strcmp(opc, "RSUB"))
            {
                a = 0;
            }
            else
            {
                char sym[OPR_LEN];
                strncpy(sym, opr, sizeof(sym) - 1);
                sym[sizeof(sym) - 1] = '\0';
                char *comma = strchr(sym, ',');
                if (comma)
                {
                    *comma = '\0';
                    char *r = comma + 1;
                    upper(r);
                    if (!strcmp(r, "X"))
                        indexed = 1;
                }
                upper(sym);
                if (!sym_find(sym, &a))
                {
                    fprintf(stderr, "ERROR: undefined symbol in PASS2: %s\n", sym);
                    exit(1);
                }
                if (indexed)
                    a |= 0x8000;
            }

            snprintf(objcode, sizeof(objcode), "%02X%04X", opv & 0xFF, a & 0xFFFF);
            objbytes = 3;
        }
        else if (!strcmp(opc, "WORD"))
        {
            unsigned int v = (unsigned int)strtoul(opr, NULL, 10); /* WORD decimal */
            snprintf(objcode, sizeof(objcode), "%06X", v & 0xFFFFFF);
            objbytes = 3;
        }
        else if (!strcmp(opc, "BYTE"))
        {
            byte_hex(opr, objcode, sizeof(objcode));
            objbytes = (unsigned)byte_len(opr);
        }
        else if (!strcmp(opc, "RESW") || !strcmp(opc, "RESB"))
        {
            text_flush(obj, t_start, t_len, t_hex);
            t_len = 0;
            t_hex[0] = '\0';
            continue;
        }
        else
        {
            fprintf(stderr, "ERROR: invalid opcode in PASS2: %s\n", opc);
            exit(1);
        }

        if (objbytes)
        {
            if (t_len == 0)
                t_start = addr;
            if (t_len + objbytes > 30)
            {
                text_flush(obj, t_start, t_len, t_hex);
                t_len = 0;
                t_hex[0] = '\0';
                t_start = addr;
            }
            strncat(t_hex, objcode, sizeof(t_hex) - strlen(t_hex) - 1);
            t_len += objbytes;
        }
    }

    fprintf(obj, "E%06X\n", exec);
    fclose(in);
    fclose(obj);
}

/* ================= main ================= */

int main(int argc, char **argv)
{
    const char *optab = (argc >= 2) ? argv[1] : "opcodes.txt";
    const char *src = (argc >= 3) ? argv[2] : "sample_input.txt";

    optab_load(optab);

    char prog[16];
    unsigned int start = 0, len = 0, exec = 0;

    pass1(src, "intermediate.txt", "symtab.txt", prog, &start, &len, &exec);
    pass2("intermediate.txt", "output.obj", prog, start, len, exec);

    printf("DONE.\nINTERMEDIATE: intermediate.txt\nSYMTAB       : symtab.txt\nOBJECT       : output.obj\n");
    return 0;
}
