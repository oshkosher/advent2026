/*
  Advent of Code 2026, Day 3: Foggy Forest

  Finding corners of a square

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


void part1(char **grid, int height, int width) {
  int square_count = 0;
  
  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      if (grid[r][c] != '#') continue;

      for (int size=1; r+size < height && c+size < width; ++size) {
        if (grid[r+size][c] == '#' &&
            grid[r][c+size] == '#' &&
            grid[r+size][c+size] == '#') {
          square_count++;
        }
      }
    }
  }
  printf("%d\n", square_count);
}


void part2(char **grid, int height, int width) {

}


int main(int argc, char **argv) {
  const char *filename = "dayXX.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  int height, width;
  char **grid = Strings_toCharGrid(input, &height, &width);
  
  part1(grid, height, width);
  part2(grid, height, width);
  
  free(grid);

  return 0;
}
