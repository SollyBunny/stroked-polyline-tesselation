build-test:
	cc spt.c main.c -lSDL3 -lm -o test -g -fsanitize=address -Wall -Wpedantic -std=c99

build:
	cc spt.c -o spt.so -lm -shared -Wall -Wpedantic -std=c99
