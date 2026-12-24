CC = gcc
CFLAGS = -Wall -Wextra

SRC_DIR = src
BUILD_DIR = build
SRCS = $(SRC_DIR)/main.c $(SRC_DIR)/lexer.c $(SRC_DIR)/symtab.c $(SRC_DIR)/encode.c $(SRC_DIR)/elf.c
OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

masm: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c $(SRC_DIR)/masm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -f masm masm.exe $(OBJS)

.PHONY: clean
