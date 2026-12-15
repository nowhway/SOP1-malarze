COMPILER = cc
FLAGS = -fsanitize=address,undefined -Wall -Wextra -std=gnu11 -pthread

.PHONY: clean paint all cutePainters awesomePainters memePainter


all: paint

clean:
	rm -f *.o paint

memePainter: paint
	./paint memePainter/meme.txt

cutePainters: paint
	./paint cutePainters/cat1.txt cutePainters/cat2.txt cutePainters/cat3.txt cutePainters/cat4.txt

awesomePainters: paint
	./paint awesomePainters/awesome1.txt awesomePainters/awesome2.txt awesomePainters/awesome3.txt


paint: utils.o main.o
	${COMPILER} $^ -o $@ ${FLAGS}

utils.o:  utils.c utils.h
	${COMPILER} -c $< -o $@ ${FLAGS}

main.o: main.c utils.h
	${COMPILER} -c $< -o $@ ${FLAGS}
