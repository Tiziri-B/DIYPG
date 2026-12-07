CC     = gcc

LDLIBS = -lm -lgmp
CFLAGS = -Wall -Wextra -g -Ifournis -Icommon -Irsa -Icodec -Ishell -Ihash -Ihash/Sha256 -Ibc
LIB_SRC  = $(wildcard common/*.c rsa/*.c codec/*.c shell/*.c hash/*.c hash/Sha256/*.c) $(filter-out bc/bc_main.c,$(wildcard bc/*.c))
LIB_OBJ  = $(patsubst %.c,build/%.o,$(LIB_SRC))
TEST_SRC = $(wildcard tests/test*.c)
TEST_BIN = $(patsubst tests/%.c,build/%,$(TEST_SRC))

all: $(TEST_BIN) diypg bc_main

build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN): build/%: tests/%.c $(LIB_OBJ)
	@mkdir -p build
	$(CC) $(CFLAGS) $< $(LIB_OBJ) -o $@ $(LDLIBS)

diypg: src/main.c $(LIB_OBJ)
	$(CC) $(CFLAGS) src/main.c $(LIB_OBJ) -o diypg $(LDLIBS)

bc_main: bc/bc_main.c $(LIB_OBJ)
	$(CC) $(CFLAGS) bc/bc_main.c $(LIB_OBJ) -o bc_main $(LDLIBS)
	

run: diypg
	./diypg

test: all
	@for t in $(TEST_BIN); do echo "== $$t"; ./$$t || exit 1; done

clean:
	rm -rf build diypg

.PHONY: all run test clean