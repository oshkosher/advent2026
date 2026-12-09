/*
  Advent of Code 2026, Day 9: Peaceful Parlor

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"

/*
value * (1 + row + 1000*col)

F 5 * 1
- 3 * (1 + 0 + 1000)
7 7 * (1 + 0 + 2000)
| 2 * (1 + 1)
| 2 * (1 + 1 + 2000)
L 11 * (1 + 2)
- 3 * (1 + 2 + 1000)
J 13 * (1 + 2 + 2000)
*/


#define MAYBE 0
#define YES 1
#define NO 2

const char *TRACES = "|-F7JL";

/* key = 4 ternary values up, right, down, left
   0=MAYBE: is a '.'
   1=YES: connects in this direction
   2=NO: does not connect in this direction */
char ACTION_TABLE[81];


const char TRACE_PRICES[256] = {
  ['|'] = 2,
  ['-'] = 3,
  ['F'] = 5,
  ['7'] = 7,
  ['L'] = 11,
  ['J'] = 13
};


int64_t printingCost(int height, int width, char **grid) {
  int64_t cost = 0;
  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      cost += TRACE_PRICES[grid[r][c]] * (1 + r + 1000*c);
    }
  }
  return cost;
}


/* Returns 1 if a cell with this value connects in the given direction.
   For example, | connects NORTH and SOUTH.
   7 connects WEST and SOUTH. */
int connectsInDirection(char value, int dir) {
  switch (dir) {
  case NORTH:
    return value == '|' || value == 'L' || value == 'J';
  case EAST:
    return value == '-' || value == 'F' || value == 'L';
  case SOUTH:
    return value == '|' || value == 'F' || value == '7';
  case WEST:
    return value == '-' || value == '7' || value == 'J';
  default:
    return 0;
  }
}


int traceMayConnect(int dirs[4], char trace) {
  for (int d=0; d < 4; ++d) {
    int connects = connectsInDirection(trace, d);
    if (connects && dirs[d] == NO)
      return 0;
    if (!connects && dirs[d] == YES)
      return 0;
  }
  return 1;
}
  


/* Given MAYBE/YES/NO in each direction, return the appropriate trace
   or '.' if ambiguous. */
char chooseConnection(int dirs[4]) {
  int n_possible = 0;
  int list_possible_traces[6];
  for (int i=0; i < 6; ++i) {
    char trace = TRACES[i];
    if (traceMayConnect(dirs, trace))
      list_possible_traces[n_possible++] = trace;
  }

  if (n_possible == 1) {
    return list_possible_traces[0];
  } else {
    return '.';
  }
}


void setAllActions() {
  memset(ACTION_TABLE, '?', 81);

  int dirs[4];
  for (int i=0; i < 81; ++i) {
    dirs[0] = i % 3;
    dirs[1] = (i/3) % 3;
    dirs[2] = (i/9) % 3;
    dirs[3] = (i/27) % 3;
    char trace = chooseConnection(dirs);
    ACTION_TABLE[i] = trace;
  }

  /* print action table

     table[k]
       |
     - J |
       -
  */
  /*
  for (int i=0; i < 81; ++i) {
    assert(ACTION_TABLE[i] != '?');
    int k = i % 3;
    char north = k==MAYBE ? '.' : k==YES ? '|' : '-';
    k = (i / 3) % 3;
    char east = k==MAYBE ? '.' : k==YES ? '-' : '|';
    k = (i / 9) % 3;
    char south = k==MAYBE ? '.' : k==YES ? '|' : '-';
    k = (i / 27) % 3;
    char west = k==MAYBE ? '.' : k==YES ? '-' : '|';
    printf("table[%d]\n  %c\n%c %c %c\n  %c\n\n",
           i, north, west, ACTION_TABLE[i], east, south);
  }
  */
}


/* Returns MAYBE, YES, or NO, for whether the cell in this direction
   connects.

   For example, say direction==NORTH.
   If I'm in row 0 then NO.
   If the cell to my north is '|' then YES.
   If it's 'J' then NO.
   If it's '.' then MAYBE.
*/
int pathFrom(int height, int width, char **grid,
             int r, int c, int direction) {
  Point adj = {r, c};

  // Cannot connect in this direction if it is out of bounds
  if (!moveBounded(&adj, direction, 1, height, width))
    return NO;

  char cell = grid[adj.r][adj.c];
  
  if (cell == '.')
    return MAYBE;

  if (connectsInDirection(cell, dirReverse(direction)))
    return YES;
  else
    return NO;
}



char deduceCell(int height, int width, char **grid,
                int r, int c) {
  int index = 0, factor = 1;
  for (int d=0; d < 4; ++d) {
    int score = pathFrom(height, width, grid, r, c, d);
    index += score * factor;
    factor *= 3;
  }

  assert(0 <= index && index < 81);
  return ACTION_TABLE[index];
}


// returns number of deductions made
int deduceTraces(int height, int width, char **grid) {
  int count_deduced = 0;
  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      if (grid[r][c] == '.') {
        char trace = deduceCell(height, width, grid, r, c);
        if (trace != '.') {
          grid[r][c] = trace;
          // printf("grid[%d][%d] = %c\n", r, c, trace);
          ++count_deduced;
        }
      }
    }
  }
  // printf("%d deductions made\n", count_deduced);
  return count_deduced;
}
  


void part1(int height, int width, char **grid) {
  int count_deduced;
  do {
    count_deduced = deduceTraces(height, width, grid);
  } while (count_deduced > 0);
  // printGrid(grid);
  
  int64_t cost = printingCost(height, width, grid);
  printf("%ld\n", (long) cost);
}


void part2(Strings *input) {

}


int main(int argc, char **argv) {
  const char *filename = "day9.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  int height, width;
  char **grid = Strings_toCharGrid(input, &height, &width);

  setAllActions();
  part1(height, width, grid);
  // part2(input);
  
  free(grid);

  return 0;
}
