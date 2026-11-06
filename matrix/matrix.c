#define _POSIX_C_SOURCE 200809L
#include <complex.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int rows, inner, cols, threads;
double complex *a, *b, *c;

void *multiply(void *arg) {
  int number = *(int *)arg;

  for (int i = number; i < rows; i += threads)
    for (int j = 0; j < cols; j++) {
      c[i * cols + j] = 0;
      for (int k = 0; k < inner; k++)
        c[i * cols + j] += a[i * inner + k] * b[k * cols + j];
    }
  return NULL;
}

void read_matrix(double complex *matrix, int count) {
  double re, im;

  for (int i = 0; i < count; i++) {
    if (scanf("%lf%lf", &re, &im) != 2 || !isfinite(re) || !isfinite(im)) {
      fputs("invalid matrix element\n", stderr);
      exit(1);
    }
    matrix[i] = re + im * I;
  }
}

int main(int argc, char **argv) {
  pthread_t ids[1024];
  int numbers[1024];
  struct timespec start, end;
  char extra;
  int error;

  if (argc != 3 || strcmp(argv[1], "-t") != 0 ||
      sscanf(argv[2], "%d%c", &threads, &extra) != 1 || threads < 1 ||
      threads > 1024) {
    fprintf(stderr, "Usage: %s -t threads (1..1024)\n", argv[0]);
    return 1;
  }

  if (scanf("%d%d%d", &rows, &inner, &cols) != 3 || rows < 1 || inner < 1 ||
      cols < 1 || rows > 4096 || inner > 4096 || cols > 4096) {
    fputs("matrix dimensions must be 1..4096\n", stderr);
    return 1;
  }
  if (threads > rows)
    threads = rows;

  a = calloc(rows * inner, sizeof(*a));
  b = calloc(inner * cols, sizeof(*b));
  c = calloc(rows * cols, sizeof(*c));
  if (!a || !b || !c) {
    perror("calloc");
    free(a);
    free(b);
    free(c);
    return 1;
  }
  read_matrix(a, rows * inner);
  read_matrix(b, inner * cols);

  if (clock_gettime(CLOCK_MONOTONIC, &start) < 0) {
    perror("clock_gettime");
    return 1;
  }
  for (int i = 0; i < threads; i++)
    numbers[i] = i;
  for (int i = 1; i < threads; i++) {
    error = pthread_create(&ids[i], NULL, multiply, &numbers[i]);
    if (error) {
      fprintf(stderr, "pthread_create: %s\n", strerror(error));
      exit(1);
    }
  }
  multiply(&numbers[0]);
  for (int i = 1; i < threads; i++) {
    error = pthread_join(ids[i], NULL);
    if (error) {
      fprintf(stderr, "pthread_join: %s\n", strerror(error));
      exit(1);
    }
  }
  if (clock_gettime(CLOCK_MONOTONIC, &end) < 0) {
    perror("clock_gettime");
    return 1;
  }
  double seconds =
      end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) / 1e9;
  fprintf(stderr, "threads=%d seconds=%.9f\n", threads, seconds);

  printf("%d %d\n", rows, cols);
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++)
      printf("%.10g %.10g ", creal(c[i * cols + j]), cimag(c[i * cols + j]));
    putchar('\n');
  }
  free(a);
  free(b);
  free(c);
  if (fflush(stdout) == EOF) {
    perror("stdout");
    return 1;
  }
  return 0;
}
