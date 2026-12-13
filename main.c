#include "utils.h"
#include <stdio.h>
#include <stdlib.h>


void usage(const char *n) {
	fprintf(stderr, "USAGE: %s <painter 1> <painter 2> ...\n", n);
	exit(EXIT_FAILURE);
}



int main(int argc, char **argv) {

	if (argc < 2)
		usage(argv[0]);

	canvas *board = initCanvas();
	char *athr = "adrian";
	setPixel(board, 1, 1, 2, athr);
	displayCanvas(board);
	pixel *p = getPixel(board, 1, 1);
	if (p)
		printf("pixel found at 1, 1 - author: %s, color code: %d\n", p->author,
			   p->paint_id);

  int tabCount = 0;
  char** tab = loadLines(argv[1], &tabCount);

  for (int i = 0; i < tabCount; i++)
    free(tab[i]);



	free(board);
  free(tab);

	exit(EXIT_SUCCESS);
}
