/*
  Advent of Code 2026, Day 1: Dusty Shed

  Find most and least common values in a list of numbers.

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
  max value < 1000*1000*1000 = 1 billion < INT_MAX
    so plain 32-bits ints should be large enough to show the result
*/
void part1(Counter counters[1000]) {
  // The list is sorted by decreasing count, so multiply the first 3
  printf("%d\n", counters[0].value * counters[1].value * counters[2].value);
}


void part2(Counter counters[1000]) {
  // Starting from the end of the sorted array, search backwards until
  // the first nonzero counters are found
  int last = 999;
  while (counters[last].count == 0)
    --last;

  // 3 least common values
  printf("%d\n", counters[last].value * counters[last-1].value *
         counters[last-2].value);
}


int main(int argc, char **argv) {
  const char *filename = "day1.in";
  if (argc >= 2) filename = argv[1];

  /* initialize array
     I used "sort -n < day1.in | tail" to verify that the numbers are
     all in the range [100,999].
  */     
  Counter counters[1000];
  for (int i=0; i < 1000; ++i) {
    counters[i].value = i;
    counters[i].count = 0;
  }

  FILE *inf = fopen(filename, "r");
  if (!inf) {
    printf("Cannot open %s\n", filename);
    return 1;
  }

  // read the data, incrementing counters
  int value;
  while (1 == fscanf(inf, "%d", &value)) {
    if (value < 0 || value >= 1000) {
      printf("Out of range value: %d\n", value);
      continue;
    }
    counters[value].count++;
  }
  fclose(inf);

  // Sort by decreasing count (with value as a secondary key just to keep
  // the output clean).
  qsort(counters, 1000, sizeof(Counter), compareCounterDecr);
  
  part1(counters);
  part2(counters);

  return 0;
}
