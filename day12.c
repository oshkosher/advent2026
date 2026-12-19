/*
  Advent of Code 2026, Day 12: Unfathomable Workshop

  Layered recursive maze.

  Solution strategy:
  Notice that the mundane version of every room has entrances in the middle
  of each wall. Find the length of the route from each entrance to every other
  entrance. Some don't connect, and I'll consider the cost of that connection
  to be -1.

  This connectivity cost can be used to compute the cost to enter a cell from
  one direction and exit it via another. If that cost is -1 then that
  traversal it not possible.

  Use these connectivity costs to compute a connectivity table for the
  recursive version of each room one level above the mundane level. Consider
  this level 1.

  Use the level 1 connectivity costs to compute level 2 connectivity costs,
  and so on.

  After 8 iterations, the answer should be the cost to enter T from the
  west side and exit the east side.

  Ed Karrels, ed.karrels@gmail.com, December 2026
*/

#include "common.h"


typedef struct {
  char name;
  int size;
  char **recursive, **mundane;

  // cost to enter mundane version via (entry) and exit via (exit)
  //   = traversal_cost[0][entry*4 + exit];
  // when entry and exit are sides NESW = [0, 1, 2, 3]
  // will be -1 if there is no connection
  int64_t traversal_cost[10][16];
  
  // These are three UTF-8 strings, of 3 characters each, but probably
  // not 3 bytes each. Do not deallocate; they point into
  // CELL_CONNECTION_DRAWINGS[]
  const char **connection_drawing;
} Room;


typedef struct {
  int row, col;
  int64_t distance;
} TraverseNode;


typedef struct {
  int64_t heap_value, heap_idx;
  int row, col;
  int dir;  // side from which the cell was entered
            // e.g. moving right into a cell is via the WEST side
} CellNode;


typedef struct {
  int64_t *table;
  int room_size;
} CellCostTable;


// m4 -DNAME=TraverseQueue -DTYPE="TraverseNode" < queue.c.m4 > day12_traverse_queue.c
#include "day12_traverse_queue_templategen.c"

// m4 -DNAME=CellNodeHeap -DTYPE="CellNode" < heap.c.m4 > day12_node_heap_templategen.c
#include "day12_cell_node_heap_templategen.c"

/*
  I tried expanding each room one level, rendering each cell as a 3x3 drawing
  depicting the connectivity of the mundane version of each room.
  Interestingly, just as all the mundane versions only connect at the midpoint
  along each wall, the expanded versions do the same. For example, here
  is 'T':


                            │                            
            ─┐    ─┐    ─┐  ├──┬─          ┌──────────   
             │     │     │  │  │           │             
 │  │  │     │     │     │  │  │     │  │  │             
 │  └──┤     └─────┤    ─┴──┤  └─────┤  └──┼───────      
 │     │           │        │        │     │             
 │     │  │        │        │        │     │           │ 
 │     │  ├─────┐  └──┬──┬──┼────    └─    ├────       │ 
 │     │  │     │     │  │  │              │           │ 
 │  │  │  │     │     │     │              │        │  │ 
 └──┴──┴──┘    ─┴─────┘     └───────      ─┼─    ┌──┴──┘ 
                                           │     │       
                                           │     │       
      ─┐    ────┬────────┬──┐           ┌──┴─────┘  ┌─   
       │        │        │  │           │           │    
 │     │        │           │  │  │  │  │           │    
 ├──┐  └─────┬──┤    ─┐     │  │  │  ├──┘  ┌────────┘    
 │  │        │  │     │     │  │  │  │     │             
    │        │        │     │  │  │  │     │           │ 
    └──┬─────┘        └──┬──┴──┤  ├──┴──┬──┴─    ┌─    │ 
       │                 │     │  │     │        │     │ 
       │           │     │     │  │     │        │     │ 
    ┌──┤       ────┼──┬──┘     └──┼─    └────────┴─────┤ 
    │  │           │  │           │                    │ 
 │  │  │  │        │  │     │     │                      
 ├──┘  ├──┤    ────┤  │    ─┤  ┌──┴─────┬──┬──┬──┐       
 │     │  │        │  │     │  │        │  │  │  │       
 │     │           │        │  │           │        │    
─┘    ─┤       ────┘       ─┼──┴────       │        ├────
       │                    │              │        │    
       │                    │                       │    
      ─┘    ──────────┬─────┼──┬──┬──┐        ┌─    │    
                      │     │  │  │  │        │     │    
 │                    │     │  │  │  │  │     │     │  │ 
 └──┐    ─┐    ───────┘    ─┘  │  │  ├──┴─    │     │  │ 
    │     │                    │  │  │        │     │  │ 
    │     │                    │  │  │        │  │  │  │ 
   ─┤    ─┴─────┬──┬────────┬──┘  │  └─      ─┼──┴──┴──┤ 
    │           │  │        │     │           │        │ 
    │           │  │        │     │           │          
    │    ───────┤  │  ┌──┬──┤  ┌──┴──┬──┬─────┴──┬─      
    │           │  │  │  │  │  │     │  │        │       
 │  │                          │     │  │        │       
 ├──┼──┬─────┐                 └──┐  │  ├──┬─    ├────   
 │  │  │     │                    │  │  │  │     │       
 │           │                    │  │  │  │     │       
 │          ─┤    ───────┬─    ┌──┤  │  │  └──┐  └─      
 │           │           │     │  │  │  │     │          
 │           │           │        │  │  │     │        │ 
 │  ┌──┬─────┴──┬──┬─────┼─       │  │  │     └──┬─────┘ 
 │  │  │        │  │     │        │  │  │        │       
 │              │        │        │     │  │     │       
 │          ─┬──┤       ─┼────    │     └──┘     └─────┐ 
 │           │  │        │        │                    │ 
             │           │        │           │        │ 
      ───────┘       ────┴──┬─    └───────────┴─      ─┘ 
                            │                            

  Looking at the rooms that make up the top wall of T:
    WsbNTNTcNqvfNvmNTRv

  q is the center. Its connectivity diagram is:
    ┌───┐
    │ │ │
    │─┼─│
    │ │ │
    └───┘

  all the rest on that wall (NRTWbcfmsv) have no connectivity from
  the north wall, so the only way in is via the q at the center.
  I suspect all rooms at all levels are the same--the only connected
  cell of each wall is the center cell.
 */


const char *CELL_CONNECTION_DRAWINGS[14 * 3] = {
  "   ",
  "   ",
  "   ", // 0: no connections
  
  " │ ",
  " └─",
  "   ", // 1: 0-1
  
  "   ",
  " ┌─",
  " │ ", // 2: 1-2
  
  "   ",
  "─┐ ",
  " │ ", // 3: 2-3
  
  " │ ",
  "─┘ ",
  "   ", // 4: 0-3
  
  " │ ",
  " │ ",
  " │ ", // 5: 0-2
  
  "   ",
  "───",
  "   ", // 6: 1-3
  
  " ╰╮",
  "╮ ╰",
  "╰╮ ", // 7: 0-1 2-3
  
  "╭╯ ",
  "╯ ╭",
  " ╭╯", // 8: 1-2 0-3
  
  " │ ",
  " ├─",
  " │ ", // 9: 0-1 1-2 0-2
  
  "   ",
  "─┬─",
  " │ ", // 10: 1-2 1-3 2-3
  
  " │ ",
  "─┤ ",
  " │ ", // 11: 0-2 0-3 2-3
  
  " │ ",
  "─┴─",
  "   ", // 12: 0-1 0-3 1-3
  
  " │ ",
  "─┼─",
  " │ " // 13: all
};


void setTraversalCost(Room *room, int level,
                      int entry_wall, int exit_wall,
                      int64_t distance) {
  if (exit_wall <= entry_wall) return;
  /*
  printf("room %c %d -> %d = %d\n", room->name, entry_wall, exit_wall,
         distance);
  */
  room->traversal_cost[level][entry_wall * 4 + exit_wall] = distance;
  room->traversal_cost[level][exit_wall * 4 + entry_wall] = distance;
}


int64_t getTraversalCost(Room *room, int level, int wall1, int wall2) {
  return room->traversal_cost[level][wall1 * 4 + wall2];
}


void traverseMundaneRoomBFS(Room *room, int entry_wall,
                            int entry_r, int entry_c) {
  char **grid = gridCopy(room->mundane, room->size, room->size);
  TraverseNode entry_node = {entry_r, entry_c, 0};
  TraverseQueue q;

  TraverseQueue_init(&q, 20);
  TraverseQueue_push_back(&q, entry_node);

  while (!TraverseQueue_is_empty(&q)) {
    TraverseNode node = TraverseQueue_pop_front(&q);
    grid[node.row][node.col] = '#';

    if (node.distance > 0) {
      if (node.row == 0) {
        setTraversalCost(room, 0, entry_wall, NORTH, node.distance + 1);
        continue;
      } else if (node.col == room->size-1) {
        setTraversalCost(room, 0, entry_wall, EAST, node.distance + 1);
        continue;
      } else if (node.row == room->size-1) {
        setTraversalCost(room, 0, entry_wall, SOUTH, node.distance + 1);
        continue;
      } else if (node.col == 0) {
        setTraversalCost(room, 0, entry_wall, WEST, node.distance + 1);
        continue;
      }
    }

    TraverseNode next;
    next.distance = node.distance + 1;

    for (int dir=0; dir < 4; ++dir) {
      if (canStep(grid, room->size, room->size,
                  node.row, node.col, dir)) {
        move_rc(&next.row, &next.col, node.row, node.col, dir, 1);
        assert(grid[next.row][next.col] != '#');
        TraverseQueue_push_back(&q, next);
      }
    }
  }

  TraverseQueue_destroy(&q);
  free(grid);
}


int areConnected(Room *room, int level, int wall1, int wall2) {
  int64_t conn = room->traversal_cost[level][wall1 * 4 + wall2];
  return conn != -1;
}


int isConnectedToAnyDoor(Room *room, int level, int wall) {
  for (int wall2 = 0; wall2 < 4; ++wall2) {
    if (wall2 == wall) continue;
    if (room->traversal_cost[level][wall * 4 + wall2] != -1) return 1;
  }
  return 0;
}


void computeTraversalCosts(Room *room) {
  /*
  for (int i=0; i < 16; ++i)
    room->traversal_cost[0][i] = -1;
  */

  traverseMundaneRoomBFS(room, NORTH, 0,            room->size/2);
  traverseMundaneRoomBFS(room, EAST,  room->size/2, room->size-1);
  traverseMundaneRoomBFS(room, SOUTH, room->size-1, room->size/2);
  traverseMundaneRoomBFS(room, WEST,  room->size/2, 0);

  // set room->connection_drawing
  int a = areConnected(room, 0, 0, 1);
  int b = areConnected(room, 0, 1, 2);
  int c = areConnected(room, 0, 2, 3);
  int d = areConnected(room, 0, 0, 3);
  int e = areConnected(room, 0, 0, 2);
  int f = areConnected(room, 0, 1, 3);

  room->connection_drawing = NULL;
  if (a) {
    if (c) {
      if (b) {
        assert(d && e && f);
        room->connection_drawing = CELL_CONNECTION_DRAWINGS + 13*3;
      } else {
        room->connection_drawing = CELL_CONNECTION_DRAWINGS + 7*3;
      }
    } else {
      if (b) {
        assert(e);
        room->connection_drawing = CELL_CONNECTION_DRAWINGS + 9*3;
      } else { // !c !b
        if (d) {
          assert(f);
          room->connection_drawing = CELL_CONNECTION_DRAWINGS + 12*3;
        } else {
          room->connection_drawing = CELL_CONNECTION_DRAWINGS + 1*3;
        }
      }
    }
  }

  else if (b) {  // and !a
    if (d) {
      assert(!(a || c || e || f));
      room->connection_drawing = CELL_CONNECTION_DRAWINGS + 8*3;
    } else if (c) {
      assert(f);
      room->connection_drawing = CELL_CONNECTION_DRAWINGS + 10*3;
    } else {
      room->connection_drawing = CELL_CONNECTION_DRAWINGS + 2*3;
    }
  }

  else if (c) {  // !a !b
    if (d) {
      assert(e);
      room->connection_drawing = CELL_CONNECTION_DRAWINGS + 11*3;
    } else {
      room->connection_drawing = CELL_CONNECTION_DRAWINGS + 3*3;
    }
  }

  else if (d) { // !a !b !c
    room->connection_drawing = CELL_CONNECTION_DRAWINGS + 4*3;
  }

  else if (e) {
    room->connection_drawing = CELL_CONNECTION_DRAWINGS + 5*3;
  }

  else if (f) {
    room->connection_drawing = CELL_CONNECTION_DRAWINGS + 6*3;
  }

  else {
    assert(!(a || b || c || d || e || f));
    room->connection_drawing = CELL_CONNECTION_DRAWINGS + 0*3;
  }
      
}


Room* readRoom(Strings *input, int *line_no) {
  // skip blank lines
  while (*line_no < input->size && 0 == Strings_get_len(input, *line_no))
    ++*line_no;

  if (*line_no >= input->size) return 0;

  Room *room = (Room*) calloc(sizeof(Room), 1);
  for (int i=0; i < 9; ++i)
    for (int j=0; j < 16; ++j)
      room->traversal_cost[i][j] = -1;

  const char *line = Strings_get(input, *line_no);
  assert(!strncmp(line, "Room \"", 6));
  room->name = line[6];

  ++*line_no;
  // blank line
  assert(0 == Strings_get_len(input, *line_no));

  ++*line_no;
  room->size = Strings_get_len(input, *line_no);
  room->recursive = gridCreate(room->size, room->size, '.');
  for (int r=0; r < room->size; ++r) {
    assert(*line_no < input->size &&
           Strings_get_len(input, *line_no) == room->size);
    gridPasteRow(room->recursive, room->size, r, 0,
                 Strings_get(input, *line_no), room->size);
    ++*line_no;
  }

  // blank line
  assert(0 == Strings_get_len(input, *line_no));

  ++*line_no;
  room->mundane = gridCreate(room->size, room->size, '.');
  for (int r=0; r < room->size; ++r) {
    assert(*line_no < input->size &&
           Strings_get_len(input, *line_no) == room->size);
    gridPasteRow(room->mundane, room->size, r, 0,
                 Strings_get(input, *line_no), room->size);
    ++*line_no;
  }

  computeTraversalCosts(room);

  return room;
}


void Room_destroy(Room *room) {
  free(room->recursive);
  free(room->mundane);
  free(room);
}


void printRoom(Room *room) {
  printf("Room \"%c\":\n\n", room->name);
  printGrid(room->recursive);
  putchar('\n');
  printGrid(room->mundane);
  for (int entry=0; entry < 3; ++entry) {
    for (int exit=entry+1; exit < 4; ++exit) {
      int ti = entry*4 + exit;
      if (room->traversal_cost[0][ti] != -1) {
        printf("traverse %d -> %d: %ld\n", entry, exit,
               (long) room->traversal_cost[0][ti]);
      }
    }
  }
  // printf("%s\n", room->connection_drawing);
  printf("┌───┐\n│%s│\n│%s│\n│%s│\n└───┘\n",
         room->connection_drawing[0],
         room->connection_drawing[1],
         room->connection_drawing[2]);
  putchar('\n');
}


/* print the connectivity drawing of one room, if it were recursed once */
void printExpandedRoom(Room *room, Room *rooms[127]) {
  for (int r=0; r < room->size; ++r) {
    for (int i=0; i < 3; ++i) {
      for (int c=0; c < room->size; ++c) {
        char name = room->recursive[r][c];
        Room *subroom = rooms[(int)name];
        fputs(subroom->connection_drawing[i], stdout);
      }
      putchar('\n');
    }
  }
  putchar('\n');
}


void parseInput(Room *rooms[127], Strings *input, char room_list[128]) {
  Room *room;
  int line_no = 0;
  int room_idx = 0;

  while ((room = readRoom(input, &line_no)) != NULL) {
    rooms[(int)room->name] = room;
    room_list[room_idx++] = room->name;
  }
  room_list[room_idx] = 0;
}


void verifyMiddleDoors(Room *r) {

  int middle = r->size / 2;

  for (int i = 0; i < r->size; ++i) {
    char expected = i == middle ? '.' : '#';

    // check top row
    char cell = r->mundane[0][i];
    if (cell != expected)
      printf("room %c mundane[0][%d] = %c\n",
             r->name, i, cell);

    // check bottom row
    cell = r->mundane[r->size-1][i];
    if (cell != expected)
      printf("room %c mundane[%d][%d] = %c\n",
             r->name, r->size-1, i, cell);

    // check left column
    cell = r->mundane[i][0];
    if (cell != expected)
      printf("room %c mundane[0][%d] = %c\n",
             r->name, i, cell);

    // check right column
    cell = r->mundane[i][r->size-1];
    if (cell != expected)
      printf("room %c mundane[%d][%d] = %c\n",
             r->name, i, r->size-1, cell);

  }
  printf("verified %c mundane\n", r->name);
}


/* Check if only the middle rooms on each wall have doors to the outside
   after (level) recursive expansions */
void checkRoomEntrances(Room *room, int level, Room *rooms[]) {
  printf("checkRoomEntrances for %c\n", room->name);
  
  for (int i=0; i < room->size; ++i) {
    int connection_expected = (i == room->size / 2);

    // north row
    char subroom_id = room->recursive[0][i];
    Room *subroom = rooms[(int)subroom_id];
    int is_conn = isConnectedToAnyDoor(subroom, level-1, NORTH);
    // printf("NORTH %d: %d\n", i, is_conn);
    if (is_conn != connection_expected)
      printf("error: north,%d %s NORTH\n", i, is_conn ? "yes" : "no");

    // east row
    subroom_id = room->recursive[i][room->size-1];
    subroom = rooms[(int)subroom_id];
    is_conn = isConnectedToAnyDoor(subroom, level-1, EAST);
    // printf("EAST %d: %d\n", i, is_conn);
    if (is_conn != connection_expected)
      printf("error: %d,east %s EAST\n", i, is_conn ? "yes" : "no");

    // south row
    subroom_id = room->recursive[room->size-1][i];
    subroom = rooms[(int)subroom_id];
    is_conn = isConnectedToAnyDoor(subroom, level-1, SOUTH);
    // printf("SOUTH %d: %d\n", i, is_conn);
    if (is_conn != connection_expected)
      printf("error: south,%d %s SOUTH\n", i, is_conn ? "yes" : "no");

    // south row
    subroom_id = room->recursive[i][0];
    subroom = rooms[(int)subroom_id];
    is_conn = isConnectedToAnyDoor(subroom, level-1, WEST);
    // printf("WEST %d: %d\n", i, is_conn);
    if (is_conn != connection_expected)
      printf("error: %d,west %s WEST\n", i, is_conn ? "yes" : "no");
  }
  printf("  room %c level %d checked\n", room->name, level);
}


CellNode *createCellNode(int row, int col, int dir,
                         int64_t cost) {
  CellNode *node = (CellNode*) malloc(sizeof(CellNode));
  assert(node);
  node->row = row;
  node->col = col;
  node->dir = dir;
  node->heap_value = cost;
  node->heap_idx = -1;
  return node;
}


void CellCostTable_init(CellCostTable *cct, Room *room) {
  cct->room_size = room->size;
  int size = room->size * room->size * 4;
  cct->table = (int64_t*) malloc(sizeof(int64_t) * size);
  assert(cct->table);
  for (int i=0; i < size; ++i)
    cct->table[i] = INT64_MAX;
}


void CellCostTable_destroy(CellCostTable *cct) {
  free(cct->table);
}


int64_t CellCostTable_get(CellCostTable *cct,
                          int row, int col, int entry_wall) {
  int idx = entry_wall + 4 * (col + cct->room_size * row);
  return cct->table[idx];
}


void CellCostTable_set(CellCostTable *cct,
                       int row, int col, int entry_wall,
                       int64_t cost) {
  int idx = entry_wall + 4 * (col + cct->room_size * row);
  cct->table[idx] = cost;
}


/* If (row,col) is within the bounds of the room, return 1.
   Otherwise set *exit_wall to the direction of the exit and return 0. */
int isInBounds(int row, int col, Room *room, int *exit_wall) {
  if (row < 0) {
    *exit_wall = NORTH;
    return 0;
  } else if (col >= room->size) {
    *exit_wall = EAST;
    return 0;
  } else if (row >= room->size) {
    *exit_wall = SOUTH;
    return 0;
  } else if (col < 0) {
    *exit_wall = WEST;
    return 0;
  } else {
    return 1;
  }
}


/* Use Dijkstra's algorithm to find the least expensive route from
   the given entry wall to every other reachable wall.
   Results will be stored in room->traversal_cost. */
void roomTraversalMinimalCost(Room *room, int level, int entry_wall,
                              Room *rooms[]) {
  // track the lowest cost found to enter each cell from each direction
  // INT64_MAX by default
  CellCostTable cost_table;
  CellCostTable_init(&cost_table, room);
  
  int middle = room->size / 2;
  int entry_r, entry_c;

  switch (entry_wall) {
  case NORTH: entry_r = 0; entry_c = middle; break;
  case EAST: entry_r = middle, entry_c = room->size - 1; break;
  case SOUTH: entry_r = room->size - 1; entry_c = middle; break;
  case WEST: entry_r = middle, entry_c = 0; break;
  default:
    assert(0 <= entry_wall && entry_wall < 4);
    return;
  }

  CellNode *entry_node = createCellNode(entry_r, entry_c, entry_wall, 0);
  CellNodeHeap node_heap;

  CellNodeHeap_init(&node_heap, 20);
  CellNodeHeap_add(&node_heap, entry_node);
  CellCostTable_set(&cost_table, entry_node->row, entry_node->col,
                    entry_wall, 0);
  // int nodes_processed = 0;
  
  while (node_heap.size > 0) {
    CellNode *node = CellNodeHeap_pop(&node_heap);
    // nodes_processed++;

    int64_t prev_cost = CellCostTable_get(&cost_table, node->row, node->col,
                                          node->dir);
    if (node->heap_value < prev_cost)
      CellCostTable_set(&cost_table, node->row, node->col, node->dir,
                        node->heap_value);

    char subroom_id = room->recursive[node->row][node->col];
    Room *subroom = rooms[(int)subroom_id];

    // if (node->heap_value > 0) {
      // if we've reached an edge, set the traversal cost
    if (node->row == 0) {
      int64_t step_cost = getTraversalCost(subroom, level-1, node->dir, NORTH);
      if (step_cost != -1) {
        setTraversalCost(room, level, entry_wall, NORTH,
                         node->heap_value + step_cost);
      }
    } else if (node->col == room->size-1) {
      int64_t step_cost = getTraversalCost(subroom, level-1, node->dir, EAST);
      if (step_cost != -1) {
        setTraversalCost(room, level, entry_wall, EAST,
                         node->heap_value + step_cost);
      }
    } else if (node->row == room->size-1) {
      int64_t step_cost = getTraversalCost(subroom, level-1, node->dir, SOUTH);
      if (step_cost != -1) {
        setTraversalCost(room, level, entry_wall, SOUTH,
                         node->heap_value + step_cost);
      }
    } else if (node->col == 0) {
      int64_t step_cost = getTraversalCost(subroom, level-1, node->dir, WEST);
      if (step_cost != -1) {
        setTraversalCost(room, level, entry_wall, WEST,
                         node->heap_value + step_cost);
      }
    }
      // }

    CellNode *next;

    // see where we can reach from here
    for (int dir=0; dir < 4; ++dir) {
      int64_t step_cost = getTraversalCost(subroom, level-1, node->dir, dir);
      if (step_cost != -1) {
        int64_t cost = node->heap_value + step_cost;
        int next_row, next_col;
        move_rc(&next_row, &next_col, node->row, node->col, dir, 1);

        int exit_wall;
        if (!isInBounds(next_row, next_col, room, &exit_wall)) {
          // we've found a way through this room
          // save the aggregate traversal cost from entry_wall to exit_wall
          setTraversalCost(room, level, entry_wall, exit_wall, cost);

          /*
          printf("cost to traverse %c.%d door %d to door %d: %ld\n",
                 room->name, level, entry_wall, exit_wall, (long)cost);
          */
          
        } else {
          next = createCellNode(next_row, next_col, dirReverse(dir), cost);
          CellNodeHeap_add(&node_heap, next);
        }
      }
    }

    free(node);
  }

  // printf("%d nodes processed\n", nodes_processed);
  CellNodeHeap_destroy(&node_heap, 1);
  CellCostTable_destroy(&cost_table);
}


void computeRecursiveTraversalCost(char room_list[], Room *rooms[], int level) {
  
  for (const char *id = room_list; *id; ++id) {
    Room *room = rooms[(int)*id];
    for (int entry_wall = 0; entry_wall < 4; ++entry_wall) {
      roomTraversalMinimalCost(room, level, entry_wall, rooms);
    }

  }
}


void part1(char room_list[], Room *rooms[]) {

}


void part2(char room_list[], Room *rooms[]) {

}


int main(int argc, char **argv) {
  const char *filename = "day12.in";
  if (argc >= 2) filename = argv[1];

  Strings *input = readFileStrings(filename);

  // index from single letter identifiers to rooms
  Room *rooms[127] = {0};

  // a string of all room identifiers, e.g. "Tt92"
  char room_list[128];

  parseInput(rooms, input, room_list);
  Strings_destroy(input);

  /*
  printf("Rooms: %s\n", room_list);
  for (const char *r = room_list; *r; ++r) {
    Room *room = rooms[(int) *r];

    printRoom(room);
    putchar('\n');
    printExpandedRoom(room, rooms);
    
    // verify that with mundame rooms they have an entry only at the middle
    // cell of each wall
    // verifyMiddleDoors(room);

    // verify that after one level of recursion there is still only doors
    // in the middle of each wall
    // checkRoomEntrances(room, 1, rooms);
  }
  */

  Room *room_T = rooms[(int)'T'];
  printf("level 0, room T traversal cost: %" PRIi64 "\n",
         getTraversalCost(room_T, 0, 3, 1));

  for (int level=1; level < 10; ++level) {
    computeRecursiveTraversalCost(room_list, rooms, level);
    printf("level %d, room T traversal cost: %" PRIi64 "\n",
           level, getTraversalCost(room_T, level, 3, 1));

    // soln: 999931864271214  (but my code is 1 too high??)
  }

  for (const char *r = room_list; *r; ++r)
    Room_destroy(rooms[(int) *r]);

  return 0;
}
