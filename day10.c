/*
  Advent of Code 2026, Day 10: Icy Expanse

  Navigating multiple mazes

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


int readGrid(Strings *input, int *line_no,
             int *height, int *width, char ***grid) {
  int n_lines = Strings_size(input);

  // skip blank line prefix
  while (*line_no < n_lines && Strings_get_len(input, *line_no) == 0)
    ++*line_no;

  if (*line_no >= n_lines) return 0;

  int first_line = *line_no;
  *width = Strings_get_len(input, *line_no);

  while (*line_no < n_lines && Strings_get_len(input, *line_no) > 0)
    ++*line_no;
  *height = *line_no - first_line;

  *grid = gridCreate(*height, *width, '.');
  for (int i=0; i < *height; ++i) {
    const char *line = Strings_get(input, first_line + i);
    memcpy((*grid)[i], line, *width);
  }

  return 1;
}


void findSafeRecursive(char **grid, int r, int c, int depth,
                      int *soln_dist) {
  char cell = grid[r][c];
  if (cell == '#' || cell == 'x') return;

  if (cell == 'S') {
    *soln_dist = depth;
    // printf("solution in %d steps\n", depth);
    return;
  }

  grid[r][c] = 'x';
  
  findSafeRecursive(grid, r-1, c, depth+1, soln_dist);
  findSafeRecursive(grid, r, c+1, depth+1, soln_dist);
  findSafeRecursive(grid, r+1, c, depth+1, soln_dist);
  findSafeRecursive(grid, r, c-1, depth+1, soln_dist);

  grid[r][c] = cell;
}  


int solutionSteps(int height, int width, char **grid) {
  int step_sum = 0;
  
  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      if (grid[r][c] == '@') {
        // printf("start at %d, %d\n", r, c);
        int soln_dist = INT_MAX;
        findSafeRecursive(grid, r, c, 0, &soln_dist);
        step_sum += soln_dist;
      }
    }
  }

  return step_sum;
}


void part1(Strings *input) {
  char **grid;
  int height, width;
  int line_no = 0;
  int64_t result_product = 1;
  
  while (readGrid(input, &line_no, &height, &width, &grid)) {
    int soln_steps = solutionSteps(height, width, grid);
    result_product *= soln_steps;
    free(grid);
  }
  printf("%ld\n", (long)result_product);
}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "day10.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  
  part1(input);
  part2(input);
  
  Strings_destroy(input);

  return 0;
}
