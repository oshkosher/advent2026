/*
  Advent of Code 2026, Day 9: Peaceful Parlor

  Inferring cell values based on adjacent cells, and tracing loops in grid.

  Ed Karrels, ed.karrels@gmail.com, December 2026

7917584989
2056 empty cells
8683480323
part1 2.54 ms
part2 515.32 ms

switch from nextEmpty to a empty list: 75ms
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
      cost += TRACE_PRICES[(int)grid[r][c]] * (1 + r + 1000*c);
    }
  }
  return cost;
}


const char *PIPES[256] = {
  ['.'] = " ",
  ['#'] = "#",
  ['|'] = "│",
  ['-'] = "─",
  ['F'] = "┌",
  ['7'] = "┐",
  ['L'] = "└",
  ['J'] = "┘"
};



void printTraces(char **grid) {
  for (char *row = *grid; row; row = *(++grid)) {
    for (char *p = row; *p; ++p)
      fputs(PIPES[(int)*p], stdout);
    putchar('\n');
  }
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


/* Given a direction coming into a pipe, returns the outgoing direction.
   otherEnd(|, NORTH) = NORTH
   otherEnd(7, EAST) = SOUTH */
int otherEnd(char trace, int incoming_dir) {
  switch (trace) {
  case '|':
    return incoming_dir == SOUTH ? SOUTH : NORTH;
  case '-':
    return incoming_dir == WEST ? WEST : EAST;
  case '7':
    return incoming_dir == EAST ? SOUTH : WEST;
  case 'J':
    return incoming_dir == EAST ? NORTH : WEST;
  case 'L':
    return incoming_dir == WEST ? NORTH : EAST;
  case 'F':
    return incoming_dir == WEST ? SOUTH : EAST;
  default:
    fprintf(stderr, "Invalid trace for otherEnd: '%c'\n", trace);
    exit(1);
    return NORTH;
  }
}

/* Table for doing quick otherEnd lookups.
   '|' is the largest, with a value of 124. */
int OTHER_END_TABLE[128 * 4];

void setOtherEndTableEntry(char trace) {
  for (int incoming_dir=0; incoming_dir < 4; ++incoming_dir) {
    int outgoing_dir = otherEnd(trace, incoming_dir);
    int index = ((int) trace) * 4 + incoming_dir;
    OTHER_END_TABLE[index] = outgoing_dir;
  }
}

void initOtherEndTable() {
  for (int i=0; i < 128*4; ++i)
    OTHER_END_TABLE[i] = -1;
  
  setOtherEndTableEntry('|');
  setOtherEndTableEntry('-');
  setOtherEndTableEntry('7');
  setOtherEndTableEntry('J');
  setOtherEndTableEntry('L');
  setOtherEndTableEntry('F');
}


/* Interestingly, otherEnd shows up as a hot spot in the profiler,
   but when I change to this version it disappears and movep becomes
   a hotspot, without the code getting any faster. */
int otherEnd2(char trace, int incoming_dir) {
  int index = ((int) trace) * 4 + incoming_dir;
  return OTHER_END_TABLE[index];
}


int traceMayConnect(const int dirs[4], char trace) {
  for (int d=0; d < 4; ++d) {
    int connects = connectsInDirection(trace, d);
    if (connects && dirs[d] == NO)
      return 0;
    if (!connects && dirs[d] == YES)
      return 0;
  }
  return 1;
}


/* Given MAYBE/YES/NO in each direction, fill possible[] with all the
   possible traces a cell could be, and return the number of entries
   in possible[]. */
int listPossibleTraces(char possible[7], const int dirs[4]) {
  int n_possible = 0;
  for (int i=0; i < 6; ++i) {
    char trace = TRACES[i];
    if (traceMayConnect(dirs, trace))
      possible[n_possible++] = trace;
  }
  possible[n_possible] = 0;
  return n_possible;
}


/* Given MAYBE/YES/NO in each direction, return the appropriate trace
   or '.' if ambiguous. */
char chooseConnection(int dirs[4]) {
  char possible[7];
  int n_possible = listPossibleTraces(possible, dirs);

  if (n_possible == 1) {
    return possible[0];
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


typedef struct {
  int height, width;
  char **grid;
  int n_obstructions;
  int n_empty;
  Point *empty_cells;
} RecursionData;


int nextEmpty(Point *p, RecursionData *data) {
  for (int r=0; r < data->height; ++r) {
    for (int c=0; c < data->width; ++c) {
      if (data->grid[r][c] == '.') {
        p->r = r;
        p->c = c;
        return 1;
      }
    }
  }
  return 0;
}


/* Follow the trace starting from (start_r, start_c) to see if it forms a loop.
   If so, return 1, else 0;
   If the loop fills the grid, set *is_complete to 1. */
int isLoop(RecursionData *data, int start_r, int start_c,
          int *is_complete) {

  *is_complete = 0;
  Point p = {start_r, start_c};
  char trace = data->grid[p.r][p.c];
  if (trace == '#' || trace == '.')
    return 0;

  int dir =
    (trace == '|' || trace == '7' || trace == 'F') ? SOUTH
    : (trace == '-' || trace == 'L') ? EAST
    : WEST;

  int loop_len = 0;
  movep(&p, dir, 1);
  while (1) {
    trace = data->grid[p.r][p.c];
    assert(trace != '#');
    if (trace == '.') return 0;
    loop_len++;
    if (p.r == start_r && p.c == start_c) break;
    dir = otherEnd(trace, dir);
    movep(&p, dir, 1);
  }

  // printf("from %d,%d loop of length %d found\n", start_r, start_c, loop_len);
  // printTraces(data->grid);
  
  *is_complete = (loop_len == data->height * data->width
                  - data->n_obstructions);
  return 1;
}



int solveRecurse(RecursionData *data, int empty_index) {
  // all filled up
  if (empty_index >= data->n_empty) return 1;
  
  Point p = data->empty_cells[empty_index];
  
  int dirs[4];
  for (int d=0; d < 4; ++d)
    dirs[d] = pathFrom(data->height, data->width, data->grid,
                       p.r, p.c, d);

  int is_complete_loop;
  char possible[7];
  int n_poss = listPossibleTraces(possible, dirs);
  for (int pi = 0; pi < n_poss; ++pi) {
    data->grid[p.r][p.c] = possible[pi];
    if (isLoop(data, p.r, p.c, &is_complete_loop)) {
      if (is_complete_loop) {
        // printf("complete loop found!\n");
        return 1;
      } else {
        continue;
      }
    }
    if (solveRecurse(data, empty_index+1)) return 1;
  }
  data->grid[p.r][p.c] = '.';
  return 0;
}


void part2(int height, int width, char **grid) {
  RecursionData recurse = {height, width, grid};
  recurse.n_obstructions = 0;
  recurse.n_empty = 0;
  for (int r=0; r < height; ++r)
    for (int c=0; c < width; ++c)
      if (grid[r][c] == '#')
        recurse.n_obstructions++;
      else if (grid[r][c] == '.')
        recurse.n_empty++;

  recurse.empty_cells = (Point*) malloc(sizeof(Point) * recurse.n_empty);
  int ei = 0;  // empty index
  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      if (grid[r][c] == '.') {
        Point *p = recurse.empty_cells + (ei++);
        p->r = r;
        p->c = c;
      }
    }
  }
  assert(ei == recurse.n_empty);

  /*
  printf("starting point:\n");
  printTraces(grid);
  printf("\n");
  */

  solveRecurse(&recurse, 0);

  free(recurse.empty_cells);
  
  // printTraces(grid);
  // printf("\n");
  
  int64_t cost = printingCost(height, width, grid);
  printf("%ld\n", (long) cost);
}


int main(int argc, char **argv) {
  const char *filename = "day9.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);
  int height, width;
  char **grid = Strings_toCharGrid(input, &height, &width);

  setAllActions();
  initOtherEndTable();
  
  // double time0 = getSeconds();
  part1(height, width, grid);
  // double time1 = getSeconds();
  part2(height, width, grid);
  // double time2 = getSeconds();

  /*
  printf("part1 %.2f ms\n", 1000*(time1 - time0));
  printf("part2 %.2f ms\n", 1000*(time2 - time1));
  */
  
  free(grid);

  return 0;
}
