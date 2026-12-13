#include "utils.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void usage(const char *n) {
	fprintf(stderr, "USAGE: %s <painter 1> <painter 2> ...\n", n);
	exit(EXIT_FAILURE);
}
void invalidCommand(char *cmd) {
	fprintf(stderr, "Invalid command encountered: %s\n", cmd);
	exit(EXIT_FAILURE);
}

typedef struct mutexes {
	pthread_mutex_t pixel_mtx[PIXELS];
} mutexes;

typedef struct thread_args {
	char *name;
	canvas *brd;
	mutexes *lockers;
	unsigned int seed;
} thread_args;

void processCommand(canvas *c, brush *b, char *command) {
	char f = command[0];
	if (f == 'M') {
		int dx = 0, dy = 0;
		switch (command[1]) {
		case 'D':
			dy = 1;
			break;
		case 'U':
			dy = -1;
			break;
		case 'L':
			dx = -1;
			break;
		case 'R':
			dx = 1;
			break;
		default:
			invalidCommand(command);
		}
		b->j += dy;
		b->i += dx;
	} else if (f == 'P') {
		b->color_id = atoi(command + 1);
		setPixel(c, b->i, b->j, b->color_id, b->user);
	} else if (isdigit(f)) {
		int i, j;
		sscanf(command, "%d,%d", &i, &j);

		b->i = i;
		b->j = j;
	} else {
		invalidCommand(command);
	}
}

void *painter(void *args) {

	thread_args *targs = args;
	canvas *board = targs->brd;
	char *name = targs->name;
	mutexes *p_mutexs = targs->lockers;
  unsigned int* pseed = &targs->seed;
  float x = (float)rand_r(pseed) / RAND_MAX * 0.5f + 0.5f;

	int tabCount = 0;
	char **tab = loadLines(name, &tabCount);

	brush b = {.color_id = 0, .i = 0, .j = 0, .user = name};

	for (int i = 0; i < tabCount; i++) {
		char *cmd = tab[i];
		if (cmd[0] == 'P') {
			int index = b.i + SIZE * b.j;
			if (index < 0 || index >= PIXELS || b.i < 0 || b.i >= SIZE ||
				b.j < 0 || b.j >= SIZE)
				continue;

			HANDLE_ERR(pthread_mutex_lock(&p_mutexs->pixel_mtx[index]));

			processCommand(board, &b, tab[i]);
      msleep(REFRESH_TIME * x);
			HANDLE_ERR(pthread_mutex_unlock(&p_mutexs->pixel_mtx[index]));
		} else {
			processCommand(board, &b, tab[i]);
		}
	}

	for (int i = 0; i < tabCount; i++)
		free(tab[i]);
	free(tab);

	return NULL;
}

int main(int argc, char **argv) {

	if (argc < 2)
		usage(argv[0]);

	canvas *board = initCanvas();
	mutexes *p_mutexes = malloc(sizeof(mutexes));
  if (p_mutexes == NULL)
    ERR("malloc");
	for (int i = 0; i < PIXELS; i++) {
		HANDLE_ERR(pthread_mutex_init(&p_mutexes->pixel_mtx[i], NULL));
	}

  srand(time(NULL));

  int numOfThreads = argc - 1;
	thread_args painters_args[numOfThreads];
	pthread_t painters_tids[numOfThreads];
	for (int i = 0; i < argc - 1; i++) {
		painters_args[i].brd = board;
		painters_args[i].name = argv[i + 1];
		painters_args[i].lockers = p_mutexes;
		painters_args[i].seed = rand();

		HANDLE_ERR(pthread_create(&painters_tids[i], NULL, painter, &painters_args[i]));
	}
  printf("Waiting for painters to finish...\n");

  int countOfPixels[numOfThreads];
  memset(countOfPixels, 0, numOfThreads * sizeof(int));
  

	for (int i = 0; i < numOfThreads; i++) {
		HANDLE_ERR(pthread_join(painters_tids[i], NULL));
	}

  for (int i = 0; i < numOfThreads; i++) {
    for (int j = 0; j < PIXELS; j++) {
      if (board->pixels[j].author == NULL) continue;
      if (strcmp(board->pixels[j].author, argv[i + 1]) == 0) {
        countOfPixels[i]++;
      }
    }
  }

	cleanTerminal();
	displayCanvas(board);
  printf("By:");
  for (int i = 0; i < numOfThreads; i++) {
    printf(" %s(%d)", argv[i+1], countOfPixels[i]);
    if (i != numOfThreads - 1) printf(",");
  } printf("\n");

	free(board);
  for(int i = 0; i < PIXELS; i++)
    pthread_mutex_destroy(&p_mutexes->pixel_mtx[i]);

  free(p_mutexes);
	exit(EXIT_SUCCESS);
}
