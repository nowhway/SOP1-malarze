#include "utils.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const char *clrs[] = {
	"\033[30;47m  \033[0m", "\033[30;42m  \033[0m", "\033[30;43m  \033[0m",
	"\033[30;44m  \033[0m", "\033[30;45m  \033[0m", "\033[30;46m  \033[0m","\033[30;40m  \033[0m",
};

#define COLORS_SIZE ((int)(sizeof(clrs) / sizeof(clrs[0])))

void cleanTerminal() {
	printf("\033[H\033[2J");
	fflush(stdout);
}
void msleep(unsigned int milisec) {
	time_t sec = (int)(milisec / 1000);
	milisec = milisec - (sec * 1000);
	struct timespec req = {0};
	req.tv_sec = sec;
	req.tv_nsec = milisec * 1000000L;
	if (nanosleep(&req, &req))
		ERR("nanosleep");
}

char **loadLines(const char *path, int *size) {
	FILE *file = fopen(path, "r");
	if (file == NULL)
		ERR("fopen");

	char **tab = (char **)malloc(sizeof(char *) * INSTRUCTIONS_DEF_CAP);
	size_t tabSize = INSTRUCTIONS_DEF_CAP;
	size_t count = 0;

	char *line = NULL;
	size_t lineLen = COMMAND_LEN;

	ssize_t read = 0;
	while ((read = getline(&line, &lineLen, file)) != -1) {
		char *entry = strdup(line);
		if (entry == NULL)
			ERR("strdup");

		if (count >= tabSize) {
			tab = realloc(tab, tabSize * 2 * sizeof(char *));
			if (tab == NULL)
				ERR("realloc");
			tabSize *= 2;
		}

		tab[count] = entry;
		count++;
	}

	if (errno != 0)
		ERR("getline");

	free(line);
	fclose(file);

	*size = count;
	return tab;
}

Canvas *initCanvas() {
	Canvas *c = malloc(sizeof(Canvas));
	for (int i = 0; i < PIXELS; i++) {
		Pixel *pix = &c->pixels[i];
		pix->author = NULL;
		pix->paint_id = 0;
	}
	return c;
}

void displayCanvas(Canvas *c) {
	char line[SIZE * 2 + 3];
	line[0] = '*';
	line[SIZE * 2 + 1] = '*';
	line[SIZE * 2 + 2] = '\0';
	memset(line + 1, '_', SIZE * 2);

	printf("%s\n", line);
	for (int i = 0; i < SIZE; i++) {
		printf("|");
		for (int j = 0; j < SIZE; j++) {
			Pixel pix = c->pixels[i * SIZE + j];
			if (pix.paint_id < 0 || pix.paint_id >= COLORS_SIZE)
				printf("X");
			else
				printf("%s", clrs[pix.paint_id]);
		}
		printf("|\n");
	}
	printf("%s\n", line);
}

void setPixel(Canvas *c, int i, int j, int p, char *a) {
	int index = i + SIZE * j;
	if (index < 0 || index >= PIXELS || i < 0 || i >= SIZE || j < 0 || j > SIZE)
		return;

	Pixel *pix = &c->pixels[index];
	pix->paint_id = p;
	pix->author = a;
}

Pixel *getPixel(Canvas *c, int i, int j) {
	int index = i + SIZE * j;
	if (index < 0 || index >= PIXELS || i < 0 || i >= SIZE || j < 0 || j > SIZE)
		return NULL;

	return &(c->pixels[index]);
}
