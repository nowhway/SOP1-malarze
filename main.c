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

int main(int argc, char **argv) {
	if (argc < 2)
		usage(argv[0]);
	
	exit(EXIT_SUCCESS);
}
