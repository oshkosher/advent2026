/*
  Advent of Code 2026, Day XX

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


void part1(Strings *input) {

}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "dayXX.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  // int height, width;
  // char **grid = Strings_toCharGrid(input, &height, &width);
  
  part1(input);
  part2(input);
  
  Strings_destroy(input);
  // free(grid);

  return 0;
}
