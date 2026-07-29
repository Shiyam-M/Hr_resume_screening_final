CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Iinclude -g
LDFLAGS := -lm

SRC_DIR := src
OBJ_DIR := build
BIN := hr_resume_screener

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

# Test build: every module EXCEPT main.c (which defines its own main()),
# plus test/test.c, linked against CUnit.
TEST_DIR := test
TEST_BIN := run_tests
LIB_SRCS := $(filter-out $(SRC_DIR)/main.c,$(SRCS))
LIB_OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(LIB_SRCS))
TEST_OBJ := $(OBJ_DIR)/test.o

.PHONY: all clean run test

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJ_DIR)/test.o: $(TEST_DIR)/test.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(TEST_BIN): $(LIB_OBJS) $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) -lcunit

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: all
	./$(BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(OBJ_DIR) $(BIN) $(TEST_BIN) shortlist_report.txt data/resumes/*.txt.tmp
