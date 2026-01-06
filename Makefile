CC := gcc
CFLAGS := -Wall -Wextra -O2 -std=c11

BIN := library
CLI := library_cli

SRC := src/main.c src/book.c src/io.c src/trie.c src/sort.c src/undo.c src/graph.c
CLI_SRC := src/cli.c
CLI_DEPS := src/book.c src/io.c

.PHONY: all run run-cli clean

all: $(BIN) $(CLI)

$(BIN): $(SRC)
	$(CC) $(CFLAGS) -o $(BIN) $(SRC)

$(CLI): $(CLI_SRC) $(CLI_DEPS)
	$(CC) $(CFLAGS) -o $(CLI) $(CLI_SRC) $(CLI_DEPS)

run: $(BIN)
	./$(BIN)

run-cli: $(CLI)
	./$(CLI) list

clean:
	rm -f $(BIN) $(CLI)
