/*
  Advent of Code 2026, Day 1: Dusty Shed

  Find most common values in a list of numbers.

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


typedef struct {
  int value, count;
} Counter;


int compareCounterDecr(const void *va, const void *vb) {
  const Counter *a = (Counter*) va;
  const Counter *b = (Counter*) vb;
  if (a->count < b->count) return +1;
  if (a->count > b->count) return -1;

  if (a->value < b->value) return -1;
  if (a->value > b->value) return +1;
  return 0;
}


/*
  I used "sort -n < day1.in | tail" to verify that the numbers are
  all in the range [100,999].
*/
void part1(const char *filename) {
  // array of up to 999
  Counter counters[1000];
  for (int i=0; i < 1000; ++i) {
    counters[i].value = i;
    counters[i].count = 0;
  }
  
  FILE *inf = fopen(filename, "r");
  if (!inf) {
    printf("Cannot open %s\n", filename);
    return;
  }

  int value;
  while (1 == fscanf(inf, "%d", &value)) {
    if (value < 0 || value >= 1000) {
      printf("Out of range value: %d\n", value);
      continue;
    }
    counters[value].count++;
  }

  qsort(counters, 1000, sizeof(Counter), compareCounterDecr);

  /*
  for (int i=0; i < 1000 && counters[i].count > 0; ++i) {
    printf("%d: %d\n", counters[i].value, counters[i].count);
  }
  */

  printf("%d\n", counters[0].value * counters[1].value * counters[2].value);
  
  fclose(inf);
}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "day1.in";
  if (argc >= 2) filename = argv[1];

  // Strings *input = readFileStrings(filename);
  
  part1(filename);
  // part2(input);
  
  // Strings_destroy(input);

  return 0;
}
