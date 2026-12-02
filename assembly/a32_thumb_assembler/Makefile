.PHONY: all clean

all: main.o asm

main.o: main.c
	$(CC) -std=c23 -c -g $< -o $@

asm: main.o
	$(CC) $^ -o $@

clean:
	@rm main.o asm
