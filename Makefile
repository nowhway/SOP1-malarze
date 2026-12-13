COMPILER = cc
FLAGS = -fsanitize=address,undefined -Wall -Wextra

.PHONY: clean paint all

all: clean paint

clean:
	rm *.o paint

paint: utils.o main.o
	${COMPILER} $^ -o $@ ${FLAGS}

utils.o: utils.h utils.c
	cc -c utils.c

main.o: main.c
	cc -c main.c
