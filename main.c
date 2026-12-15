#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

void usage(const char *n) {
	fprintf(stderr, "USAGE: %s <painter 1> <painter 2> ...\n", n);
	exit(EXIT_FAILURE);
}
void invalidCommand(char *cmd) {
	fprintf(stderr, "Invalid command encountered: %s\n", cmd);
	exit(EXIT_FAILURE);
}

typedef struct painter_packet Painter_packet;

typedef struct SharedMem {
	pthread_mutex_t pixel_mtx[PIXELS];

	pthread_mutex_t state_mtx;

	int stop;
	int done;
  int waterSpilled;

	Canvas *canvas;

	int numOfPainters;
	Painter_packet *packets;
} SharedMem;

typedef struct painter_packet {
	char *brush_name;
	SharedMem *sharedMem;
	unsigned int seed;
	pthread_t tid;

	// współdzielona część pakietu
	float progress;
	pthread_mutex_t progress_mtx;
	int active;
	pthread_mutex_t active_mtx;
} Painter_packet;

typedef struct signal_packet {
	SharedMem *sharedMem;
	sigset_t *set;
	pthread_t tid;
	unsigned int seed;
} Signal_packet;

typedef struct Items {
	char **list;
	int count;
} Items;

void processCommand(Canvas *c, Brush *b, char *command) {
	char cmd = command[0];
	if (cmd == 'M') {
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
	} else if (cmd == 'P') {
		b->color_id = atoi(command + 1);
		setPixel(c, b->i, b->j, b->color_id, b->user);
	} else if (isdigit(cmd)) {
		int i, j;
		sscanf(command, "%d,%d", &i, &j);

		b->i = i;
		b->j = j;
	} else {
		invalidCommand(command);
	}
}
void instructionsCleanup(void *args) {
	Items *items = args;
	for (int i = 0; i < items->count; i++) {
		free(items->list[i]);
	}
	free(items->list);
}

void mutexCleanUnlock(void *args) {
	pthread_mutex_t *mtx = args;
	HANDLE_ERR(pthread_mutex_unlock(mtx));
}

void *painter(void *args) {

	Painter_packet *t_args = args;
	Canvas *canvas = t_args->sharedMem->canvas;
	char *brush_name = t_args->brush_name;
	SharedMem *sharedMem = t_args->sharedMem;
	unsigned int *pseed = &t_args->seed;

	float speed = (float)rand_r(pseed) / RAND_MAX * 0.5f + 0.5f;

	int oldstate = 0;
	HANDLE_ERR(pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &oldstate));
	int instructionCount = 0;
	char **instructionSet = loadLines(brush_name, &instructionCount);

	Items instructions = {.list = instructionSet, .count = instructionCount};
	pthread_cleanup_push(instructionsCleanup, &instructions);
	HANDLE_ERR(pthread_setcancelstate(oldstate, NULL));

	Brush b = {.color_id = 0, .i = 0, .j = 0, .user = brush_name};

	int out = 1;

	for (int i = 0; i < instructionCount && out; i++) {
		char *cmd = instructionSet[i];
		if (cmd[0] == 'P') {
			int index = b.i + SIZE * b.j;
			if (b.i < 0 || b.i >= SIZE || b.j < 0 || b.j >= SIZE)
				continue;

			HANDLE_ERR(pthread_mutex_lock(&sharedMem->pixel_mtx[index]));
			pthread_cleanup_push(mutexCleanUnlock,
								 &sharedMem->pixel_mtx[index]);
			processCommand(canvas, &b, instructionSet[i]);
			msleep(REFRESH_TIME * speed);
			pthread_cleanup_pop(1);

		} else {
			processCommand(canvas, &b, instructionSet[i]);
		}
		HANDLE_ERR(pthread_mutex_lock(&t_args->progress_mtx));
		t_args->progress = (float)(i + 1) / instructionCount;
		HANDLE_ERR(pthread_mutex_unlock(&t_args->progress_mtx));

		HANDLE_ERR(pthread_mutex_lock(&sharedMem->state_mtx));
		if (sharedMem->stop)
			out = 0;
		HANDLE_ERR(pthread_mutex_unlock(&sharedMem->state_mtx));
	}

	HANDLE_ERR(pthread_mutex_lock(&t_args->active_mtx));
	t_args->active = 0;
	HANDLE_ERR(pthread_mutex_unlock(&t_args->active_mtx));

	pthread_cleanup_pop(1);
	return NULL;
}

void *signal_thread(void *args) {
	Signal_packet *targs = args;
	sigset_t *set = targs->set;
	SharedMem *sharedMem = targs->sharedMem;

	alarm(1);
	pthread_mutex_t *state_mtx = &sharedMem->state_mtx;
	int sig = 0;
	do {
		HANDLE_ERR(sigwait(set, &sig));
		switch (sig) {
		case SIGUSR2: {

			// należy mieć pewność że po wylosowaniu aktywnego malarza, ten nie
			// zmieni stanu na nieaktywny wobec tego trzeba zablokować zamiane
			// stanu na chwile u wszystkich, wybrać jednego aktywnego i wywołac
			// cancel.
			int activePaintersCount = 0;
			for (int i = 0; i < sharedMem->numOfPainters; i++) {
				HANDLE_ERR(
					pthread_mutex_lock(&sharedMem->packets[i].active_mtx));
				if (sharedMem->packets[i].active)
					activePaintersCount++;
			}
			if (activePaintersCount < 1) {
				for (int i = 0; i < sharedMem->numOfPainters; i++) {
					HANDLE_ERR(pthread_mutex_unlock(
						&sharedMem->packets[i].active_mtx));
				}
				break;
			}

			int randPick = rand_r(&targs->seed) % activePaintersCount;
			for (int i = 0; i < sharedMem->numOfPainters; i++) {
				if (sharedMem->packets[i].active) {
					if (randPick == 0) {
						randPick = i;
						break;
					} else {
						randPick--;
					}
				}
			}
			pthread_t th = sharedMem->packets[randPick].tid;
			int err = pthread_cancel(th);
			if (err != 0 && err != ESRCH)
				HANDLE_ERR(err);
			sharedMem->packets[randPick].active = 0;

			for (int i = 0; i < sharedMem->numOfPainters; i++) {
				HANDLE_ERR(
					pthread_mutex_unlock(&sharedMem->packets[i].active_mtx));
			}
			break;
		}

		case SIGUSR1: {

      HANDLE_ERR(pthread_mutex_lock(&sharedMem->state_mtx));
      sharedMem->waterSpilled = 1;
      HANDLE_ERR(pthread_mutex_unlock(&sharedMem->state_mtx));

			for (int i = 0; i < PIXELS; i++) {
				HANDLE_ERR(pthread_mutex_lock(&sharedMem->pixel_mtx[i]));
			}

			for (int i = 0; i < SIZE; i++) {
				for (int j = 0; j < SIZE; j++) {
					setPixel(sharedMem->canvas, i, j, 0, NULL);
				}
			}

			for (int i = 0; i < PIXELS; i++) {
				HANDLE_ERR(pthread_mutex_unlock(&sharedMem->pixel_mtx[i]));
			}
			break;
		}

		case SIGINT:

			HANDLE_ERR(pthread_mutex_lock(state_mtx));
			sharedMem->stop = 1;
			HANDLE_ERR(pthread_mutex_unlock(state_mtx));

			alarm(0);
			break;

		case SIGALRM:

			HANDLE_ERR(pthread_mutex_lock(state_mtx));
			if (sharedMem->done) {
				HANDLE_ERR(pthread_mutex_unlock(state_mtx));
				alarm(0);
				return NULL;
			} else
				HANDLE_ERR(pthread_mutex_unlock(state_mtx));

			cleanTerminal();
			printf("> Malowanie w toku:\n");
			for (int i = 0; i < sharedMem->numOfPainters; i++) {

				float progress_value = 0.0f;
				pthread_mutex_t *progress_mtx =
					&sharedMem->packets[i].progress_mtx;

				HANDLE_ERR(pthread_mutex_lock(progress_mtx));
				progress_value = sharedMem->packets[i].progress;
				HANDLE_ERR(pthread_mutex_unlock(progress_mtx));

				char progress_bar[13] = "[----------]";
				for (int j = 0; j < (int)(10 * progress_value); j++)
					progress_bar[j + 1] = '#';

				printf("\t %s %s %.f%%\n", sharedMem->packets[i].brush_name,
					   progress_bar, progress_value * 100);
			}
			printf("> Malowanie możesz przerwać przy pomocy <C-C>\n");
			alarm(1);
			break;

		default:
			fprintf(stderr, "! unknown signal catched.\n");
			exit(EXIT_FAILURE);
		}
	} while (1);

	return NULL;
}

int main(int argc, char **argv) {
	if (argc < 2)
		usage(argv[0]);

	Canvas *canvas = initCanvas();
	SharedMem *sharedMem = malloc(sizeof(SharedMem));
	if (sharedMem == NULL)
		ERR("malloc");
	sharedMem->stop = 0;
  sharedMem->waterSpilled = 0;

	int numOfThreads = argc - 1;
	for (int i = 0; i < PIXELS; i++)
		HANDLE_ERR(pthread_mutex_init(&sharedMem->pixel_mtx[i], NULL));
	HANDLE_ERR(pthread_mutex_init(&sharedMem->state_mtx, NULL));
	sharedMem->canvas = canvas;

	srand(time(NULL));

	sigset_t set;
	sigemptyset(&set);
	sigaddset(&set, SIGINT);
	sigaddset(&set, SIGALRM);
	sigaddset(&set, SIGUSR1);
	sigaddset(&set, SIGUSR2);
	HANDLE_ERR(pthread_sigmask(SIG_BLOCK, &set, NULL));

	Painter_packet painters_packet[numOfThreads];
	for (int i = 0; i < numOfThreads; i++) {
		painters_packet[i].brush_name = argv[i + 1];
		painters_packet[i].sharedMem = sharedMem;
		painters_packet[i].seed = rand();
		painters_packet[i].progress = 0.0f;
		painters_packet[i].active = 1;

		HANDLE_ERR(pthread_mutex_init(&painters_packet[i].progress_mtx, NULL));
		HANDLE_ERR(pthread_mutex_init(&painters_packet[i].active_mtx, NULL));
		HANDLE_ERR(pthread_create(&painters_packet[i].tid, NULL, painter,
								  &painters_packet[i]));
	}
	sharedMem->numOfPainters = numOfThreads;
	sharedMem->packets = painters_packet;
	sharedMem->done = 0;

	Signal_packet signal_packet = {
		.sharedMem = sharedMem,
		.set = &set,
		.seed = rand(),
	};
	HANDLE_ERR(pthread_create(&signal_packet.tid, NULL, signal_thread,
							  &signal_packet));

	printf("> Waiting for painters to finish...\n");

	int countOfPixels[numOfThreads];
	memset(countOfPixels, 0, numOfThreads * sizeof(int));

  int cancelledPainters[numOfThreads];
  memset(cancelledPainters, 0, numOfThreads * sizeof(int));

	for (int i = 0; i < numOfThreads; i++) {
		void *rtrn = NULL;
		HANDLE_ERR(pthread_join(painters_packet[i].tid, &rtrn));
		if (rtrn == PTHREAD_CANCELED) {
      cancelledPainters[i] = 1;
		}
	}

	HANDLE_ERR(pthread_mutex_lock(&sharedMem->state_mtx));
	sharedMem->done = 1;
	HANDLE_ERR(pthread_mutex_unlock(&sharedMem->state_mtx));

	HANDLE_ERR(pthread_kill(signal_packet.tid, SIGALRM));
	HANDLE_ERR(pthread_join(signal_packet.tid, NULL));

	for (int i = 0; i < numOfThreads; i++) {
		for (int j = 0; j < PIXELS; j++) {
			if (canvas->pixels[j].author == NULL)
				continue;
			if (canvas->pixels[j].author == argv[i + 1])
				countOfPixels[i]++;
		}
	}

	cleanTerminal();
	if (sharedMem->stop) {
		printf("> Painters have been brutally stopped ;C\n");
	}
  for(int i = 0; i < numOfThreads; i++) {
    if (cancelledPainters[i])
			printf("> painter %s was cancelled at %.f%%\n", argv[i + 1]
          ,painters_packet[i].progress * 100);
  }

  if (sharedMem->waterSpilled) {
    printf("> Water was spilled at canvas while painters were painting!\n");
  }

	displayCanvas(canvas);

	printf("By:");
	for (int i = 0; i < numOfThreads; i++) {
		printf(" %s(%d)", argv[i + 1], countOfPixels[i]);
		if (i != numOfThreads - 1)
			printf(",");
	}
	printf("\n");

	// czyszczenie
	free(canvas);
	HANDLE_ERR(pthread_mutex_destroy(&sharedMem->state_mtx));
	for (int i = 0; i < PIXELS; i++)
		HANDLE_ERR(pthread_mutex_destroy(&sharedMem->pixel_mtx[i]));

	for (int i = 0; i < numOfThreads; i++) {
		HANDLE_ERR(pthread_mutex_destroy(&painters_packet[i].progress_mtx));
		HANDLE_ERR(pthread_mutex_destroy(&painters_packet[i].active_mtx));
	}

	free(sharedMem);
	exit(EXIT_SUCCESS);

}
