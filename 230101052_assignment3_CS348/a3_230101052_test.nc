/* ============================================================
   a3_roll_test.nc  –  Comprehensive test for the nanoC lexer
   Tests every lexical rule defined in the nanoC specification
   ============================================================ */

// ── 1. Keywords ────────────────────────────────────────────────
int main() {
    int    a;
    char   c;
    float  f;
    double d;
    short  s;
    long   l;
    void   *ptr;
    Bool   flag;
    signed   si;
    unsigned ui;
    static   int st_var;

    if (a > 0) {
        a = 1;
    } else {
        a = 0;
    }

    while (a < 10) {
        a++;
    }

    do {
        a--;
    } while (a > 0);

    for (int i = 0; i < 5; i++) {
        continue;
    }

    switch (a) {
        case 1:
            break;
        default:
            return 0;
    }

    return 0;
}

// ── 2. Identifiers ─────────────────────────────────────────────
int x;
int _underscore;
int camelCase;
int ALL_CAPS;
int id123;
int _1leading;
int a1b2c3;
int Z;

// ── 3. Integer Constants ───────────────────────────────────────
int iz = 0;
int i1 = 1;
int i9 = 9;
int big = 123456789;
int med = 42;

// ── 4. Floating-point Constants ────────────────────────────────
float f1 = 3.14;
float f2 = 0.5;
float f3 = 100.;
float f4 = .75;
float f5 = 1.0;
float f6 = 999.999;

// ── 5. Character Constants ─────────────────────────────────────
char ch1 = 'a';
char ch2 = 'Z';
char ch3 = '0';
char ch4 = ' ';
char esc1 = '\'';
char esc2 = '\"';
char esc3 = '\?';
char esc4 = '\\';
char esc5 = '\a';
char esc6 = '\b';
char esc7 = '\f';
char esc8 = '\n';
char esc9 = '\r';
char esc10= '\t';
char esc11= '\v';

// ── 6. String Literals ─────────────────────────────────────────
char *s1 = "hello";
char *s2 = "";
char *s3 = "with spaces";
char *s4 = "escape: \n \t \\ \"";
char *s5 = "nanoC lexer test 123!";

// ── 7. Punctuators ─────────────────────────────────────────────
int arr[10];
arr[0] = (1 + 2);

int n = 5;
n++;
n--;

int b  = ~n;
int bx = n & 255;
int by = n | 15;
int bz = n ^ 170;
int bl = n << 2;
int brt = n >> 1;

int r1 = n + 1;
int r2 = n - 1;
int r3 = n * 2;
int r4 = n / 2;
int r5 = n % 3;

if (n < 10 && n > 0) {}
if (n <= 5 || n >= 3) {}
if (n == 5) {}
if (n != 4) {}
if (!flag) {}

int t = (n > 0) ? n : -n;

n  = 0;
n += 1;
n -= 1;
n *= 2;
n /= 2;
n %= 3;
n <<= 1;
n >>= 1;
n &= 255;
n ^= 15;
n |= 1;

int p, q, rv;
p = 1; q = 2; rv = p + q;

int val = (rv > 0) ? 1 : 0;

#define MAX 100

// ── 8. Comments ────────────────────────────────────────────────

// Single-line comment.

/* Multi-line
   block comment. */

/* block comment ends here */ int after_comment = 0;

// ── 9. Error tokens (uncomment to test) ────────────────────────
// @
// `
// $