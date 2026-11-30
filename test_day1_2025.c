/*
  Advent of Code 2025, Day 1: Secret Entrance

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


void solve_both_parts(FILE *inf) {
  int pos = 50;
  int part1_zeros = 0, part2_zeros = 0;
  char dir;
  int clicks;

  while (2 == fscanf(inf, " %c%d", &dir, &clicks)) {
    if (dir == 'L') {
      if (pos == 0) part2_zeros--;
      pos -= clicks;
      while (pos < 0) {
        pos += 100;
        part2_zeros++;
      }
      if (pos == 0) {
        part2_zeros++;
      }
    } else if (dir == 'R') {
      pos += clicks;
      while (pos >= 100) {
        pos -= 100;
        part2_zeros++;
      }
    }
    if (pos == 0) part1_zeros++;
  }

  printf("%d\n", part1_zeros);
  printf("%d\n", part2_zeros);
}


int main(int argc, char **argv) {
  const char *filename = "test_day1_2025.in";
  if (argc >= 2) filename = argv[1];
  FILE *inf = fopen(filename, "r");
  if (!inf) {
    printf("Failed to open %s\n", filename);
    return 1;
  }
  
  solve_both_parts(inf);

  return 0;
}
