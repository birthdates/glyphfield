CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Wshadow
LDFLAGS ?= -lm

VERSION := 0.1.0
CPPFLAGS += -DGLYPHFIELD_VERSION=\"$(VERSION)\"

SRC_CORE := src/font.c src/physics.c src/store.c src/theme.c src/tui.c
OBJ_CORE := $(patsubst src/%.c,build/%.o,$(SRC_CORE))
OBJ_MAIN := build/main.o
BIN      := build/glyphfield
TEST_BIN := build/glyphfield_tests

.PHONY: all run test bench clean

all: $(BIN)

build:
	mkdir -p build

build/%.o: src/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIN): $(OBJ_CORE) $(OBJ_MAIN)
	$(CC) $(OBJ_CORE) $(OBJ_MAIN) -o $@ $(LDFLAGS)

run: $(BIN)
	./$(BIN)

test: $(OBJ_CORE) tests/test_main.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OBJ_CORE) tests/test_main.c -o $(TEST_BIN) $(LDFLAGS)
	./$(TEST_BIN)

bench: $(BIN)
	./$(BIN) --bench

clean:
	rm -rf build dist glyphfield glyphfield_tests
