%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* -------------------------------------------------------
   Output files
   ------------------------------------------------------- */
FILE *token_file;  
FILE *st_file;      

/* -------------------------------------------------------
   Symbol table
   ------------------------------------------------------- */
#define ST_MAX 4096

typedef struct {
    char *name;
    int   first_line;
} STEntry;

STEntry sym_table[ST_MAX];
int     st_size = 0;

/* Returns index if found, -1 otherwise */
int st_lookup(const char *name) {
    for (int i = 0; i < st_size; i++)
        if (strcmp(sym_table[i].name, name) == 0)
            return i;
    return -1;
}

/* Insert if new; return index */
int st_insert(const char *name, int lineno) {
    int idx = st_lookup(name);
    if (idx != -1) return idx;
    if (st_size >= ST_MAX) {
        fprintf(stderr, "Symbol table overflow at line %d\n", lineno);
        return -1;
    }
    sym_table[st_size].name       = strdup(name);
    sym_table[st_size].first_line = lineno;
    return st_size++;
}

/* -------------------------------------------------------
   Line counter
   ------------------------------------------------------- */
%}

%option yylineno

/* -------------------------------------------------------
   Definitions
   ------------------------------------------------------- */

/* Identifiers */
LETTER      [a-zA-Z_]
DIGIT       [0-9]
NONZERO     [1-9]
ID          {LETTER}({LETTER}|{DIGIT})*

/* Integer constants */
INT_CONST   (0|{NONZERO}{DIGIT}*)

/* Floating-point constants */
DIGIT_SEQ   {DIGIT}+
FRAC        ({DIGIT_SEQ}?\.{DIGIT_SEQ}|{DIGIT_SEQ}\.)
FLOAT_CONST {FRAC}

/* Escape sequences */
ESC         (\\\'|\\\"|\\\?|\\\\|\\a|\\b|\\f|\\n|\\r|\\t|\\v)

/* Character constant */
CCHAR       ([^'\\\n]|{ESC})
CHAR_CONST  \'({CCHAR})+\'

/* String literal */
SCHAR       ([^"\\\n]|{ESC})
STR_LIT     \"({SCHAR})*\"

/* Whitespace */
WS          [ \t\r]+

%%

 /* ===========================================================
    1. COMMENTS
    =========================================================== */

"/*"([^*]|\*+[^/])*\*+"/"  {
    for (int i = 0; yytext[i]; i++)
        if (yytext[i] == '\n') yylineno++;
    fprintf(token_file, "<COMMENT, line %d>\n", yylineno);
}

"//"[^\n]*  {
    fprintf(token_file, "<COMMENT, line %d>\n", yylineno);
}

 /* ===========================================================
    2. KEYWORDS
    =========================================================== */

"break"     { fprintf(token_file, "<KEYWORD, break, line %d>\n",    yylineno); }
"case"      { fprintf(token_file, "<KEYWORD, case, line %d>\n",     yylineno); }
"char"      { fprintf(token_file, "<KEYWORD, char, line %d>\n",     yylineno); }
"continue"  { fprintf(token_file, "<KEYWORD, continue, line %d>\n", yylineno); }
"default"   { fprintf(token_file, "<KEYWORD, default, line %d>\n",  yylineno); }
"do"        { fprintf(token_file, "<KEYWORD, do, line %d>\n",       yylineno); }
"double"    { fprintf(token_file, "<KEYWORD, double, line %d>\n",   yylineno); }
"else"      { fprintf(token_file, "<KEYWORD, else, line %d>\n",     yylineno); }
"float"     { fprintf(token_file, "<KEYWORD, float, line %d>\n",    yylineno); }
"for"       { fprintf(token_file, "<KEYWORD, for, line %d>\n",      yylineno); }
"if"        { fprintf(token_file, "<KEYWORD, if, line %d>\n",       yylineno); }
"int"       { fprintf(token_file, "<KEYWORD, int, line %d>\n",      yylineno); }
"long"      { fprintf(token_file, "<KEYWORD, long, line %d>\n",     yylineno); }
"return"    { fprintf(token_file, "<KEYWORD, return, line %d>\n",   yylineno); }
"short"     { fprintf(token_file, "<KEYWORD, short, line %d>\n",    yylineno); }
"signed"    { fprintf(token_file, "<KEYWORD, signed, line %d>\n",   yylineno); }
"static"    { fprintf(token_file, "<KEYWORD, static, line %d>\n",   yylineno); }
"unsigned"  { fprintf(token_file, "<KEYWORD, unsigned, line %d>\n", yylineno); }
"void"      { fprintf(token_file, "<KEYWORD, void, line %d>\n",     yylineno); }
"while"     { fprintf(token_file, "<KEYWORD, while, line %d>\n",    yylineno); }
"Bool"      { fprintf(token_file, "<KEYWORD, Bool, line %d>\n",     yylineno); }

 /* ===========================================================
    3. IDENTIFIERS
    =========================================================== */

{ID}  {
    int idx = st_insert(yytext, yylineno);
    fprintf(token_file, "<IDENTIFIER, %s, line %d>\n", yytext, yylineno);
    (void)idx;
}

 /* ===========================================================
    4. CONSTANTS
    =========================================================== */

{FLOAT_CONST}  {
    fprintf(token_file, "<FLOAT_CONSTANT, %s, line %d>\n", yytext, yylineno);
}

{INT_CONST}  {
    fprintf(token_file, "<INTEGER_CONSTANT, %s, line %d>\n", yytext, yylineno);
}

{CHAR_CONST}  {
    fprintf(token_file, "<CHAR_CONSTANT, %s, line %d>\n", yytext, yylineno);
}

 /* Unterminated character constant – error */
\'[^\'\n]*\n  {
    fprintf(stderr, "Error: Unterminated character constant at line %d\n", yylineno);
    yylineno++;
}

 /* ===========================================================
    5. STRING LITERALS
    =========================================================== */

{STR_LIT}  {
    fprintf(token_file, "<STRING_LITERAL, %s, line %d>\n", yytext, yylineno);
}

 /* Unterminated string literal – error */
\"[^\"\n]*\n  {
    fprintf(stderr, "Error: Unterminated string literal at line %d\n", yylineno);
    yylineno++;
}

 /* ===========================================================
    6. PUNCTUATORS (longest tokens first)
    =========================================================== */

"..."  { fprintf(token_file, "<PUNCTUATOR, ..., line %d>\n", yylineno); }
"<<="  { fprintf(token_file, "<PUNCTUATOR, <<=, line %d>\n", yylineno); }
">>="  { fprintf(token_file, "<PUNCTUATOR, >>=, line %d>\n", yylineno); }

"->"   { fprintf(token_file, "<PUNCTUATOR, ->, line %d>\n",  yylineno); }
"++"   { fprintf(token_file, "<PUNCTUATOR, ++, line %d>\n",  yylineno); }
"--"   { fprintf(token_file, "<PUNCTUATOR, --, line %d>\n",  yylineno); }
"<<"   { fprintf(token_file, "<PUNCTUATOR, <<, line %d>\n",  yylineno); }
">>"   { fprintf(token_file, "<PUNCTUATOR, >>, line %d>\n",  yylineno); }
"<="   { fprintf(token_file, "<PUNCTUATOR, <=, line %d>\n",  yylineno); }
">="   { fprintf(token_file, "<PUNCTUATOR, >=, line %d>\n",  yylineno); }
"=="   { fprintf(token_file, "<PUNCTUATOR, ==, line %d>\n",  yylineno); }
"!="   { fprintf(token_file, "<PUNCTUATOR, !=, line %d>\n",  yylineno); }
"&&"   { fprintf(token_file, "<PUNCTUATOR, &&, line %d>\n",  yylineno); }
"||"   { fprintf(token_file, "<PUNCTUATOR, ||, line %d>\n",  yylineno); }
"*="   { fprintf(token_file, "<PUNCTUATOR, *=, line %d>\n",  yylineno); }
"/="   { fprintf(token_file, "<PUNCTUATOR, /=, line %d>\n",  yylineno); }
"%="   { fprintf(token_file, "<PUNCTUATOR, %%=, line %d>\n", yylineno); }
"+="   { fprintf(token_file, "<PUNCTUATOR, +=, line %d>\n",  yylineno); }
"-="   { fprintf(token_file, "<PUNCTUATOR, -=, line %d>\n",  yylineno); }
"&="   { fprintf(token_file, "<PUNCTUATOR, &=, line %d>\n",  yylineno); }
"^="   { fprintf(token_file, "<PUNCTUATOR, ^=, line %d>\n",  yylineno); }
"|="   { fprintf(token_file, "<PUNCTUATOR, |=, line %d>\n",  yylineno); }

"["    { fprintf(token_file, "<PUNCTUATOR, [, line %d>\n",   yylineno); }
"]"    { fprintf(token_file, "<PUNCTUATOR, ], line %d>\n",   yylineno); }
"("    { fprintf(token_file, "<PUNCTUATOR, (, line %d>\n",   yylineno); }
")"    { fprintf(token_file, "<PUNCTUATOR, ), line %d>\n",   yylineno); }
"{"    { fprintf(token_file, "<PUNCTUATOR, {, line %d>\n",   yylineno); }
"}"    { fprintf(token_file, "<PUNCTUATOR, }, line %d>\n",   yylineno); }
"."    { fprintf(token_file, "<PUNCTUATOR, ., line %d>\n",   yylineno); }
"&"    { fprintf(token_file, "<PUNCTUATOR, &, line %d>\n",   yylineno); }
"*"    { fprintf(token_file, "<PUNCTUATOR, *, line %d>\n",   yylineno); }
"+"    { fprintf(token_file, "<PUNCTUATOR, +, line %d>\n",   yylineno); }
"-"    { fprintf(token_file, "<PUNCTUATOR, -, line %d>\n",   yylineno); }
"~"    { fprintf(token_file, "<PUNCTUATOR, ~, line %d>\n",   yylineno); }
"!"    { fprintf(token_file, "<PUNCTUATOR, !, line %d>\n",   yylineno); }
"/"    { fprintf(token_file, "<PUNCTUATOR, /, line %d>\n",   yylineno); }
"%"    { fprintf(token_file, "<PUNCTUATOR, %%, line %d>\n",  yylineno); }
"<"    { fprintf(token_file, "<PUNCTUATOR, <, line %d>\n",   yylineno); }
">"    { fprintf(token_file, "<PUNCTUATOR, >, line %d>\n",   yylineno); }
"^"    { fprintf(token_file, "<PUNCTUATOR, ^, line %d>\n",   yylineno); }
"|"    { fprintf(token_file, "<PUNCTUATOR, |, line %d>\n",   yylineno); }
"?"    { fprintf(token_file, "<PUNCTUATOR, ?, line %d>\n",   yylineno); }
":"    { fprintf(token_file, "<PUNCTUATOR, :, line %d>\n",   yylineno); }
";"    { fprintf(token_file, "<PUNCTUATOR, ;, line %d>\n",   yylineno); }
"="    { fprintf(token_file, "<PUNCTUATOR, =, line %d>\n",   yylineno); }
","    { fprintf(token_file, "<PUNCTUATOR, ,, line %d>\n",   yylineno); }
"#"    { fprintf(token_file, "<PUNCTUATOR, #, line %d>\n",   yylineno); }

 /* ===========================================================
    7. WHITESPACE / NEWLINES
    =========================================================== */

\n   { yylineno++; }
{WS} { /* skip */ }

 /* ===========================================================
    8. CATCH-ALL: unknown character → lexical error
    =========================================================== */

.  {
    fprintf(stderr, "Error: Unknown character '%s' at line %d\n", yytext, yylineno);
    fprintf(token_file, "<ERROR, %s, line %d>\n", yytext, yylineno);
}

%%

/* -------------------------------------------------------
   Dump symbol table
   ------------------------------------------------------- */
void dump_symbol_table(void) {
    fprintf(st_file, "%-5s  %-32s  %s\n", "Index", "Identifier", "First Line");
    fprintf(st_file, "%-5s  %-32s  %s\n", "-----", "----------", "----------");
    for (int i = 0; i < st_size; i++)
        fprintf(st_file, "%-5d  %-32s  %d\n", i, sym_table[i].name, sym_table[i].first_line);
}

/* -------------------------------------------------------
   main
   ------------------------------------------------------- */
int main(int argc, char *argv[]) {
    token_file = fopen("a3_230101052_token.txt", "w");
    if (!token_file) { perror("Cannot open a3_roll_token.txt"); return 1; }

    st_file = fopen("a3_230101052_st.txt", "w");
    if (!st_file) { perror("Cannot open a3_roll_st.txt"); return 1; }

    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (!yyin) { perror(argv[1]); return 1; }
    }

    yylex();
    dump_symbol_table();

    fclose(token_file);
    fclose(st_file);

    printf("Tokenization complete.\n");
    printf("  Tokens  -> a3_roll_token.txt\n");
    printf("  Symbols -> a3_roll_st.txt\n");

    return 0;
}

int yywrap(void) { return 1; }