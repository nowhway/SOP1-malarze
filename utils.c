#include "utils.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *clrs[] = {
	"\033[30;47m  \033[0m", "\033[30;42m  \033[0m", "\033[30;43m  \033[0m",
	"\033[30;44m  \033[0m", "\033[30;45m  \033[0m", "\033[30;46m  \033[0m",
};

#define ERR(n)                                                                 \
	(perror(n), fprintf(stderr, "%s in %s : %d\n", n, __FILE__, __LINE__),     \
	 exit(EXIT_FAILURE))

#define COLORS_SIZE ((int)(sizeof(clrs) / sizeof(clrs[0])))
#define COMMAND_LEN 16
#define INSTRUCTIONS_DEF_CAP 16

char** loadLines(const char *path, int *size) {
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
			tab = realloc(tab, tabSize * 2);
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

canvas *initCanvas() {
	canvas *c = malloc(sizeof(canvas));
	for (int i = 0; i < PIXELS; i++) {
		pixel *pix = &c->pixels[i];
		pix->author = NULL;
		pix->paint_id = 0;
	}
	return c;
}

void displayCanvas(canvas *c) {
	char line[SIZE * 2 + 3];
	line[0] = '*';
	line[SIZE * 2 + 1] = '*';
	line[SIZE * 2 + 2] = '\0';
	memset(line + 1, '_', SIZE * 2);

	printf("%s\n", line);
	for (int i = 0; i < SIZE; i++) {
		printf("|");
		for (int j = 0; j < SIZE; j++) {
			pixel pix = c->pixels[i * SIZE + j];
			if (pix.paint_id < 0 || pix.paint_id >= COLORS_SIZE)
				printf("X");
			else
				printf("%s", clrs[pix.paint_id]);
		}
		printf("|\n");
	}
	printf("%s\n", line);
}

void setPixel(canvas *c, int i, int j, int p, char *a) {
	int index = i * SIZE + j;
	if (index < 0 || index >= PIXELS)
		return;

	pixel *pix = &c->pixels[index];
	pix->paint_id = p;
	pix->author = a;
}

pixel *getPixel(canvas *c, int i, int j) {
	int index = i * SIZE + j;
	if (index < 0 || index >= PIXELS)
		return NULL;

	return &(c->pixels[index]);
}
