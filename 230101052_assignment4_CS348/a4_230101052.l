%{
#include "y.tab.h"
%}

%option noyywrap

DIGIT       [0-9]
LETTER      [A-Za-z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INTCONST    (0[xX][0-9A-Fa-f]+)|({DIGIT}+)
FCONST      ({DIGIT}+\.{DIGIT}*|{DIGIT}*\.{DIGIT}+)([eE][+-]?{DIGIT}+)?
CHARCONST   \'([^\\\n]|(\\.))\'
STR         \"([^\\\n]|(\\.))*\"

%%

[ \t\r\n]+                    ;
"/*"([^*]|\*+[^*/])*\*+"/"  ;
"//"[^\n]*                    ;

"static"        { return STATIC; }
"void"          { return VOID; }
"char"          { return CHAR; }
"short"         { return SHORT; }
"int"           { return INT; }
"long"          { return LONG; }
"float"         { return FLOAT; }
"double"        { return DOUBLE; }
"signed"        { return SIGNED; }
"unsigned"      { return UNSIGNED; }
"Bool"          { return BOOL; }
"_Bool"         { return BOOL; }

"if"            { return IF; }
"else"          { return ELSE; }
"while"         { return WHILE; }
"do"            { return DO; }
"for"           { return FOR; }
"continue"      { return CONTINUE; }
"break"         { return BREAK; }
"return"        { return RETURN; }
"case"          { return CASE; }
"default"       { return DEFAULT; }

"++"            { return INC_OP; }
"--"            { return DEC_OP; }
"<<="           { return LEFT_ASSIGN; }
">>="           { return RIGHT_ASSIGN; }
"<<"            { return LEFT_OP; }
">>"            { return RIGHT_OP; }
"<="            { return LE_OP; }
">="            { return GE_OP; }
"=="            { return EQ_OP; }
"!="            { return NE_OP; }
"&&"            { return AND_OP; }
"||"            { return OR_OP; }
"*="            { return MUL_ASSIGN; }
"/="            { return DIV_ASSIGN; }
"%="            { return MOD_ASSIGN; }
"+="            { return ADD_ASSIGN; }
"-="            { return SUB_ASSIGN; }
"&="            { return AND_ASSIGN; }
"^="            { return XOR_ASSIGN; }
"|="            { return OR_ASSIGN; }
"..."           { return ELLIPSIS; }

{FCONST}         { return CONSTANT; }
{INTCONST}       { return CONSTANT; }
{CHARCONST}      { return CONSTANT; }
{STR}            { return STRING_LITERAL; }
{ID}             { return IDENTIFIER; }

.                { return yytext[0]; }

%%
