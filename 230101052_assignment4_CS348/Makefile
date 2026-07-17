LEX_FILE = a4_230101052.l
YACC_FILE = a4_230101052.y
TARGET = a.out
TEST_FILE = a4_230101052_test.nc

all: $(TARGET)

$(TARGET): lex.yy.c y.tab.c y.tab.h
	gcc lex.yy.c y.tab.c -o $(TARGET)

y.tab.c y.tab.h: $(YACC_FILE)
	yacc -d $(YACC_FILE)

lex.yy.c: $(LEX_FILE) y.tab.h
	flex $(LEX_FILE)

run: $(TARGET)
	./$(TARGET) < $(TEST_FILE)

clean:
	rm -f lex.yy.c y.tab.c y.tab.h $(TARGET)
