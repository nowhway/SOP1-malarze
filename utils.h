#define SIZE 20
#define PIXELS SIZE * SIZE

typedef struct pixel {
  int paint_id;
  char* author;
} pixel;

typedef struct canvas {
  pixel pixels[PIXELS];
} canvas;

void displayCanvas(canvas* c);
pixel* getPixel(canvas* c, int i, int j);
void setPixel(canvas* c, int i, int j, int p, char* a);
char** loadLines(const char* path, int* count);
canvas* initCanvas();
