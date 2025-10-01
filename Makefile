build-test:
	cc spt.c main.c -lSDL3 -lm -o test -g -fsanitize=address

build:
	cc spt.c -o spt.so -lm -shared
