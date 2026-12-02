/*
  Advent of Code 2026, Day 2: Fulminating Farmland

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


int letterMod(char c) {
  switch (c) {
  case 'r': return 0;
  case 'o': return 1;
  case 'y': return 2;
  case 'g': return 3;
  case 'b': return 4;
  case 'v': return 5;
  default:
    printf("Invalid letter '%c'\n", c);
    return 0;
  }
}


void part1(const char *line) {
  int pos = 0;
  for (const char *rd = line; *rd; ++rd) {
    int lm = letterMod(*rd);
    int pm = pos % 6;

    // advance until (pos % 6) == letterMod(*rd)
    if (lm <= pm) lm += 6;
    pos += lm - pm;
    
    // printf("%c: %d\n", *rd, pos);
  }
  printf("%d\n", pos);
}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "day2.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  const char *line = Strings_get(input, 0);
  
  part1(line);
  // part2(input);
  
  Strings_destroy(input);
  // free(grid);

  return 0;
}
