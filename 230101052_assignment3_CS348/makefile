# Makefile for Assignment 3 – nanoC Lexer


ROLL      = 230101052
LEX_FILE  = a3_$(ROLL).l
C_FILE    = lex.yy.c
BINARY    = lexer
TEST_FILE = a3_$(ROLL)_test.nc

all: $(BINARY)

$(C_FILE): $(LEX_FILE)
	flex $(LEX_FILE)

$(BINARY): $(C_FILE)
	gcc -o $(BINARY) $(C_FILE) -lfl

run: $(BINARY)
	./$(BINARY) $(TEST_FILE)

clean:
	rm -f $(C_FILE) $(BINARY) a3_$(ROLL)_token.txt a3_$(ROLL)_st.txt

.PHONY: all run clean