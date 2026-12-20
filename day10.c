/*
  Advent of Code 2026, Day 10: Icy Expanse

  Navigating multiple mazes

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


typedef struct {
  int heap_value, heap_idx;
  int cost;
  int n_bots;
  Point bots[1];  // allocate extra space to fit n_bots
} State;


// m4 -DNAME=StateHeap -DTYPE="State" < heap.c.m4 > day10_state_heap_templategen.c
#include "day10_state_heap_templategen.c"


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

State* State_create(int n_bots) {
  if (n_bots < 1) n_bots = 1;
  size_t size = sizeof(State) + sizeof(Point) * (n_bots-1);
  State *s = (State*) calloc(size, 1);
  s->n_bots = n_bots;
  assert(s);
  return s;
}

int State_keysEqual(const State *a, const State *b) {
  if (a->n_bots != b->n_bots) return 0;
  return !memcmp(a->bots, b->bots, sizeof(Point) * a->n_bots);
}


uint32_t State_keyHash(const State *s) {
  return hash(s->bots, sizeof(Point) * s->n_bots);
}


int State_is_solved(const State *s, const State *safe_rooms) {
  assert(s->n_bots == safe_rooms->n_bots);
  for (int i=0; i < s->n_bots; ++i) {
    const Point *a = s->bots + i, *b = safe_rooms->bots + i;
    if (a->r != b->r || a->c != b->c)
      return 0;
  }
  return 1;
}


State* State_copy_unused(const State *s) {
  State* copy = State_create(s->n_bots);
  /*
  copy->cost = s->cost;
  memcpy(copy->bots, s->bots, sizeof(Point) * s->n_bots);
  */
  memcpy(copy, s, sizeof(State) + sizeof(Point) * (s->n_bots - 1));
  return copy;
}

void State_print(const State *s, char **grid) {
  printf("[");
  for (int i=0; i < s->n_bots; ++i) {
    if (i > 0) putchar(' ');
    printf("%d,%d", s->bots[i].r, s->bots[i].c);
  }
  printf("] cost=%d togo=%d\n", s->cost, s->heap_value);

  if (grid) {
    for (int i=0; i < s->n_bots; ++i) {
      const Point *bot = s->bots + i;
      grid[bot->r][bot->c] = '@';
    }
    printGrid(grid);
    for (int i=0; i < s->n_bots; ++i) {
      const Point *bot = s->bots + i;
      grid[bot->r][bot->c] = '.';
    }
  }

}


/* Returns a new state representing this one after every bot has been
   told to take one step in (direction). */
State* State_create_moved(const State *s, char **grid, int direction) {
  State *moved = State_create(s->n_bots);
  moved->heap_value = moved->cost = s->cost + 1;
  moved->heap_idx = -1;

  for (int bi=0; bi < s->n_bots; ++bi) {
    const Point *bot = s->bots + bi;
    Point adj = move(*bot, direction, 1);
    if (grid[adj.r][adj.c] == '#') {
      moved->bots[bi] = *bot;
    } else {
      moved->bots[bi] = adj;
    }
  }

  return moved;
}


/* Simple closed hash table, linear probing.
   Capacity will always be a power of two, so
   hash % capacity == hash & (capacity - 1) */
typedef struct {
  int size, capacity;
  State **slots;
} StateTable;


void StateTable_init(StateTable *table) {
  table->size = 0;
  table->capacity = 1024;
  table->slots = (State**) calloc(sizeof(State*), table->capacity);
  assert(table->slots);
}

void StateTable_destroy(StateTable *table) {
  for (int i=0; i < table->capacity; ++i)
    if (table->slots[i]) free(table->slots[i]);
  free(table->slots);
}

// look up a state where state->bots[] is the key
int StateTable_find_slot(StateTable *table, State *state) {
  uint32_t h = State_keyHash(state);
  int slot = h & (table->capacity - 1);

  while (1) {
    if (!table->slots[slot] ||
        State_keysEqual(state, table->slots[slot]))
      return slot;
    if (++slot == table->capacity) slot = 0;
  }
}


void StateTable_grow(StateTable *table) {
  // save the old table
  State **old_slots = table->slots;
  int old_capacity = table->capacity;

  // allocate new table
  table->capacity *= 2;
  table->slots = (State**) calloc(sizeof(State*), table->capacity);
  assert(table->slots);

  // rehash all the items into the new table
  for (int i=0; i < old_capacity; ++i) {
    if (old_slots[i]) {
      int new_slot = StateTable_find_slot(table, old_slots[i]);
      table->slots[new_slot] = old_slots[i];
    }
  }
  free(old_slots);
}


/* Store State object in the table, and take ownership of the object.
   The object will be free()d in StateTable_destroy. */
int StateTable_set(StateTable *table, State *state) {
  int slot = StateTable_find_slot(table, state);
  if (table->slots[slot] == 0) {
    // table->slots[slot] = State_copy(state);
    table->slots[slot] = state;
    table->size++;

    if (table->size * 2 > table->capacity)
      StateTable_grow(table);

    return 1;
  } else {
    // this shouldn't happen
    assert(0);
    table->slots[slot]->cost = state->cost;
    return 0;
  }
}


/* If a table entry matches (key), return it, otherwise NULL */
State* StateTable_get(StateTable *table, State *key) {
  int slot = StateTable_find_slot(table, key);
  return table->slots[slot];
}


/* Make an overlay of the grid that lists the minimum distance from a
   safe room. For example, with this grid:

   # # # # # # # # # # # # # # # # # # #
   # @ # . . . # @ . . . . # @ . . . . #
   # . # . # . # . # # # . # . # # # # #
   # . . . # . # . # . # . # . # . . . #
   # . # # # # # . # . # . # . # . # . #
   # . . . . S # . . . # S # . . . # S #
   # # # # # # # # # # # # # # # # # # #

   The togo overlap would be:

   # # # # # # # # # # # # # # # # # # #
   # 8 #101112 # 8 7 6 5 4 #1213141516 #
   # 7 # 9 #13 # 9 # # # 3 #11 # # # # #
   # 6 7 8 #14 #10 #16 # 2 #10 # 4 3 2 #
   # 5 # # # # #11 #15 # 1 # 9 # 5 # 1 #
   # 4 3 2 1 0 #121314 # 0 # 8 7 6 # 0 #
   # # # # # # # # # # # # # # # # # # #

   Generate it by doing a DFS traversal from each safe room.
*/
void recurseSafeRoomDistance(int *togo, int width, char **grid,
                             int row, int col, int dist) {
  if (grid[row][col] == '#') return;
  char save = grid[row][col];
  grid[row][col] = '#';

  togo[row*width + col] = dist;
  recurseSafeRoomDistance(togo, width, grid, row-1, col, dist+1);
  recurseSafeRoomDistance(togo, width, grid, row, col+1, dist+1);
  recurseSafeRoomDistance(togo, width, grid, row+1, col, dist+1);
  recurseSafeRoomDistance(togo, width, grid, row, col-1, dist+1);

  grid[row][col] = save;
}
  

int *createDistanceFromGoalMap(int height, int width, char **grid,
                               State *safe_rooms) {
  int *togo = (int*) calloc(sizeof(int), height * width);

  for (int i=0; i < safe_rooms->n_bots; ++i) {
    Point *p = safe_rooms->bots + i;
    recurseSafeRoomDistance(togo, width, grid, p->r, p->c, 0);
  }

  // print togo overlay
  /*
  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      printf("%3d", togo[r*width + c]);
    }
    putchar('\n');
  }
  putchar('\n');
  */
  
  return togo;
}


/* set state->heap_value to the maximum of the distance-to-goal values
   at each bot position */
void setDistanceToGo(State *state, int *togo_map, int width) {
  int max_togo = 0;
  for (int i=0; i < state->n_bots; ++i) {
    Point *p = state->bots + i;
    int togo = togo_map[p->r * width + p->c];
    if (togo > max_togo) max_togo = togo;
  }
  state->heap_value = max_togo + state->cost;
}


int multiSolutionSteps(int height, int width, char **grid) {
  int n_bots = gridCount(grid, '@');
  State *state = State_create(n_bots);
  State *safe_rooms = State_create(n_bots);
  int bot_id = 0, safe_id = 0;
  int solution_cost = -1;

  // make a copy of the grid with robots removed for using with State_print()
  char **grid_copy = gridCopy(grid, height, width);

  for (int r=0; r < height; ++r) {
    for (int c=0; c < width; ++c) {
      if (grid_copy[r][c] == '@')
        grid_copy[r][c] = '.';

      if (grid[r][c] == '@') {
        Point *p = &state->bots[bot_id++];
        p->r = r;
        p->c = c;
      } else if (grid[r][c] == 'S') {
        Point *p = &safe_rooms->bots[safe_id++];
        p->r = r;
        p->c = c;
      }
    }
  }

  int *togo = createDistanceFromGoalMap(height, width, grid, safe_rooms);

  setDistanceToGo(state, togo, width);

  /*
  printf("%d bots: ", n_bots);
  State_print(state, 0);
  printf("safe rooms: ");
  State_print(safe_rooms, 0);
  */

  StateTable seen_states;
  StateTable_init(&seen_states);
  StateHeap state_heap;
  StateHeap_init(&state_heap, 100);

  // add initial state to the heap
  StateHeap_add(&state_heap, state);
  StateTable_set(&seen_states, state);
  int max_cost_seen = -1;

  while (1) {
    // pop lowest-cost state from the heap
    state = StateHeap_pop(&state_heap);

    if (state->cost > max_cost_seen) {
      max_cost_seen = state->cost;
      /*
      printf("cost is up to %d, %d states seen\n", max_cost_seen,
            seen_states.size);
      */
    }

    if (State_is_solved(state, safe_rooms)) {
      /*
      printf("SOLVED! ");
      State_print(state, 0);
      */
      solution_cost = state->cost;
      break;
    }

    // printf("\nstate popped ");
    // State_print(state, grid_copy);

    // if it is a solved state, we're done

    for (int dir=0; dir < 4; ++dir) {
      State *moved = State_create_moved(state, grid, dir);
      setDistanceToGo(moved, togo, width);

      // printf("try %c: ", "NESW"[dir]);
      // State_print(moved, grid_copy);

      State *prev = StateTable_get(&seen_states, moved);
      if (prev) {
        // printf("  has been seen with cost %d\n", prev->cost);
        if (prev->cost > moved->cost) {
          
          // printf("  decrease cost\n");
          prev->heap_value = moved->heap_value;
          prev->cost = moved->cost;
          // printf("  changing heap value of heap_idx=%d\n", prev->heap_idx);
          StateHeap_key_changed(&state_heap, prev);
        }
        free(moved);
      } else {
        // printf("  is new state\n");
        StateTable_set(&seen_states, moved);
        StateHeap_add(&state_heap, moved);
      }

    }
  }

  StateHeap_destroy(&state_heap, 0);
  StateTable_destroy(&seen_states);
  free(safe_rooms);
  free(grid_copy);
  free(togo);

  return solution_cost;
}


void part2(Strings *input) {
  char **grid;
  int height, width;
  int line_no = 0;
  int64_t result_product = 1;

  while (readGrid(input, &line_no, &height, &width, &grid)) {
    int soln_steps = multiSolutionSteps(height, width, grid);
    result_product *= soln_steps;
    free(grid);
    // putchar('\n');
  }

  printf("%" PRIi64 "\n", result_product);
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
