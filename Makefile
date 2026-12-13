COMPILER = cc
FLAGS = -fsanitize=address,undefined -Wall -Wextra -std=gnu11

.PHONY: clean paint all

all: clean paint

clean:
	rm *.o paint

paint: utils.o main.o
	${COMPILER} $^ -o $@ ${FLAGS}

utils.o: utils.h utils.c
	${COMPILER} -c utils.c ${FLAGS}

main.o: main.c
	${COMPILER} -c main.c ${FLAGS}
