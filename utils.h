#define SIZE 20
#define PIXELS SIZE * SIZE

#define ERR(n)                                                                 \
	(perror(n), fprintf(stderr, "%s in %s : %d\n", n, __FILE__, __LINE__),       \
	 exit(EXIT_FAILURE))


#define HANDLE_ERR(func)                                                             \
    ({                                                                               \
        int __result = func;                                                         \
        if (__result)                                                                \
        {                                                                            \
            fprintf(stderr, #func);                                                  \
            fprintf(stderr, ": %s %s:%d\n", strerror(__result), __FILE__, __LINE__); \
            exit(EXIT_FAILURE);                                                      \
        }                                                                            \
    })

#define COMMAND_LEN 16
#define INSTRUCTIONS_DEF_CAP 16
#define REFRESH_TIME 100

typedef struct Brush {
  int i, j;
  int color_id;
  char* user;
} Brush;


typedef struct Pixel {
  int paint_id;
  char* author;
} Pixel;

typedef struct Canvas {
  Pixel pixels[PIXELS];
} Canvas;

void cleanTerminal();
void msleep(unsigned int milisec);
void displayCanvas(Canvas* c);
Pixel* getPixel(Canvas* c, int i, int j);
void setPixel(Canvas* c, int i, int j, int p, char* a);
char** loadLines(const char* path, int* count);
Canvas* initCanvas();
