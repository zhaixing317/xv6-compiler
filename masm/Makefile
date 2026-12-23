CC = gcc
CFLAGS = -Wall -Wextra
OBJS = main.o lexer.o symtab.o encode.o elf.o

masm: $(OBJS)
	$(CC) $(CFLAGS) -o masm $(OBJS)

%.o: %.c masm.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f masm masm.exe $(OBJS)

.PHONY: clean
