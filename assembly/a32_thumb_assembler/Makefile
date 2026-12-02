.PHONY: all clean

all: main.o asm

main.o: main.c
	$(CC) -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -std=c23 -c -g $< -o $@

asm: main.o
	$(CC) -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 $^ -o $@

clean:
	@rm main.o asm
