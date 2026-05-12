CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Isrc

SRC = src/main.c src/lexer.c src/parser.c src/ast.c src/codegen_c.c src/ir.c src/lower.c
OBJ = $(SRC:.c=.o)
TARGET = yarc

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

src/%.o: src/%.c src/lexer.h src/token.h src/parser.h src/ast.h src/codegen_c.h src/ir.h src/lower.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

run: all
	./$(TARGET)

.PHONY: all clean run