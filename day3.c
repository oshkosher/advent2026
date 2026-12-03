/*
  Advent of Code 2026, Day 3: Foggy Forest

  Finding corners of squares at any angle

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

  // faster version, using the tree list
  /*
  for (int ti=0; ti < tree_count; ++ti) {
    Point *tree = &trees[ti];

    // find a second tree in this row
    for (int next = ti+1;
         next < tree_count && trees[next].r == tree->r;
         ++next) {
      int size = trees[next].c - tree->c;
      if (tree->r + size >= height) continue;
      if (grid[tree->r + size][tree->c] == '#' &&
          grid[tree->r + size][tree->c + size] == '#') {
        ++square_count;
      }
    }
  }
  */
  
  printf("%d\n", square_count);
}


void listTrees(char **grid, int height, int width,
               int *tree_count, Point **tree_listp) {
  // first count the trees
  *tree_count = 0;
  for (int r=0; r < height; ++r)
    for (int c=0; c < width; ++c)
      if (grid[r][c] == '#')
        ++*tree_count;

  // allocate the array
  Point *trees = (Point*) malloc(sizeof(Point) * *tree_count);
  *tree_listp = trees;

  // fill the array
  int tree_idx = 0;
  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      if (grid[r][c] == '#') {
        trees[tree_idx].r = r;
        trees[tree_idx++].c = c;
      }
    }
  }

  /*
  // verify the array
  if (tree_idx != *tree_count) {
    printf("tree count mismatch %d vs %d\n", tree_idx, *tree_count);
  }

  for (tree_idx=0; tree_idx < *tree_count; ++tree_idx) {
    if (grid[trees[tree_idx].r][trees[tree_idx].c] != '#') {
      printf("no tree at [%d] = %d,%d\n", tree_idx,
             trees[tree_idx].r, trees[tree_idx].c);
    }
  }
  */
}


void part2(char **grid, int height, int width) {
  int tree_count;
  Point *trees;
  listTrees(grid, height, width, &tree_count, &trees);
  // printf("%d trees found in %dx%d grid\n", tree_count, height, width);

  int square_count = 0;
  for (int ti=0; ti < tree_count; ++ti) {
    // tree at upper-left corner
    Point *t = &trees[ti];

    // find a second tree at least one column right and zero or more
    // rows below

    for (int ti2 = ti+1; ti2 < tree_count; ++ti2) {
      Point *t2 = &trees[ti2];

      // the trees are ordered such that t2->r must be >= t->r
      assert(t2->r >= t->r);

      // must be to the right of the first tree
      if (t2->c <= t->c) continue;

      int dr = t2->r - t->r;  // # of units below
      int dc = t2->c - t->c;  // # of units right

      // check that the other corners of the square are within range
      // and have a tree at them
      int r3 = t2->r + dc;
      int c3 = t2->c - dr;
      if (r3 >= height || c3 < 0 || grid[r3][c3] != '#') continue;

      int r4 = t->r + dc;
      int c4 = t->c - dr;
      if (r4 >= height || c4 < 0 || grid[r4][c4] != '#') continue;

      // printf("square at %d,%d dr=%d dc=%d\n", t->r, t->c, dr, dc);
      ++square_count;
    }
  }

  free(trees);

  printf("%d\n", square_count);
}


int main(int argc, char **argv) {
  const char *filename = "day3.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  int height, width;
  char **grid = Strings_toCharGrid(input, &height, &width);
  
  part1(grid, height, width);
  part2(grid, height, width);
  
  free(grid);
  
  return 0;
}
